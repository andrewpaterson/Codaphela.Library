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
#include "BaseLib/StringHelper.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "SourceFile.h"
#include "CPPScope.h"
#include "CPPSyntaxKind.h"
#include "CPPSyntaxDeclarator.h"
#include "CPPSyntaxFunctionDefinition.h"
#include "CPPSyntaxFunctionSuffix.h"
#include "CPPSyntaxSimpleDeclaration.h"
#include "CPPSyntaxInitDeclarator.h"
#include "CPPSyntaxDeclSpecifiers.h"
#include "CPPSyntaxClassSpecifier.h"
#include "CPPSyntaxEnumSpecifier.h"
#include "CPPSyntaxLinkageSpecification.h"
#include "CPPSyntaxNamespace.h"
#include "CPPSyntaxForStatement.h"
#include "CPPAccess.h"
#include "CPPSyntaxCallExpression.h"
#include "CPPSyntaxIdExpression.h"
#include "CPPSyntaxMemberExpression.h"
#include "CPPSyntaxBinaryExpression.h"
#include "CPPSyntaxUnaryExpression.h"
#include "CPPSyntaxParameter.h"
#include "CPPSyntaxParenthesisedExpression.h"
#include "CPPSyntaxMemberInitializer.h"
#include "CPPSyntaxName.h"
#include "CPPSyntaxNameComponent.h"
#include "CPPSyntaxTranslationUnit.h"
#include "CPPSyntaxTypeParameter.h"
#include "SourceFile.h"
#include "BaseLib/ArrayInt64.h"
#include "CPPIndex.h"
#include "CPPSemanticPass.h"
#include "CPPSyntaxEnums.h"


//A name more than this many columns before a place doesn't cover it (FindSymbolAt).
#define CPP_INDEX_MAX_NAME_LENGTH	256


//////////////////////////////////////////////////////////////////////////
//
// The index of sz in pcSet, -1 if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
static int FindCPPIndexText(CHashSetString<>* pcSet, const char* sz)
{
	size	uiIndex;

	uiIndex = pcSet->Find(sz);
	return (uiIndex == ARRAY_ELEMENT_NOT_FOUND) ? -1 : (int)uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// A place in a file as one number: 20 bits of file, 24 of line and 20
// of column.
//
//////////////////////////////////////////////////////////////////////////
int64 GetCPPIndexLocationKey(uint32 uiFile, int iLine, int iColumn)
{
	return (int64)(((uint64)uiFile << 44) | (((uint64)iLine & 0xFFFFFF) << 20) | ((uint64)iColumn & 0xFFFFF));
}


//////////////////////////////////////////////////////////////////////////
//
// Where the name starting at uiStart in an index key ends: at its
// parameters' (, its template arguments' < or the key's end.  9 for
// CMap::Add(int) from 6.
//
//////////////////////////////////////////////////////////////////////////
size FindCPPKeyNameEnd(const char* szKey, size uiStart)
{
	size	uiEnd;

	for (uiEnd = uiStart; (szKey[uiEnd] != '\0') && (szKey[uiEnd] != '(') && (szKey[uiEnd] != '<'); uiEnd++)
	{
	}
	return uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a member function's name starts in its index key, after its
// class's key and ::, the < > of templates skipped: 6 in
// CMap::Add(Ptr<CImage>).  0 if the key has no ( or no class.
//
//////////////////////////////////////////////////////////////////////////
size FindCPPMemberNameStart(const char* szKey)
{
	size	uiOpen;
	size	uiName;
	int		iDepth;

	iDepth = 0;
	for (uiOpen = 0; szKey[uiOpen] != '\0'; uiOpen++)
	{
		if (szKey[uiOpen] == '<')
		{
			iDepth++;
		}
		else if (szKey[uiOpen] == '>')
		{
			iDepth--;
		}
		else if ((szKey[uiOpen] == '(') && (iDepth == 0))
		{
			break;
		}
	}
	if (szKey[uiOpen] == '\0')
	{
		return 0;
	}
	iDepth = 0;
	for (uiName = uiOpen; uiName >= 2; uiName--)
	{
		if (szKey[uiName - 1] == '>')
		{
			iDepth++;
		}
		else if (szKey[uiName - 1] == '<')
		{
			iDepth--;
		}
		else if ((iDepth == 0) && (szKey[uiName - 1] == ':') && (szKey[uiName - 2] == ':'))
		{
			return uiName;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexSymbol::Init(const char* szKey, ECPPSymbolKind eKind)
{
	mszKey.Init(szKey);
	meKind = eKind;
	masLocations.Init();
	maiBases.Init();
	maiDerived.Init();
	mbVirtual = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexSymbol::Kill(void)
{
	maiDerived.Kill();
	maiBases.Kill();
	masLocations.Kill();
	mszKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the symbol is defined (a function's body, a class's members),
// NULL if no unit added defines it.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CCPPIndexSymbol::GetDefinition(void)
{
	size	i;

	for (i = 0; i < masLocations.NumElements(); i++)
	{
		if (masLocations.Get(i)->uiRole == CPPIR_Definition)
		{
			return masLocations.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the symbol is first declared without being defined, NULL if
// only its definition declares it.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CCPPIndexSymbol::GetDeclaration(void)
{
	size	i;

	for (i = 0; i < masLocations.NumElements(); i++)
	{
		if (masLocations.Get(i)->uiRole == CPPIR_Declaration)
		{
			return masLocations.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the symbol is first declared, its definition if only that
// declares it, NULL if neither is known.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CCPPIndexSymbol::GetDeclarationOrDefinition(void)
{
	SCPPIndexLocation*	psLocation;

	psLocation = GetDeclaration();
	return psLocation ? psLocation : GetDefinition();
}


size CCPPIndexSymbol::NumLocations(void) const { return masLocations.NumElements(); }
SCPPIndexLocation* CCPPIndexSymbol::GetLocation(size uiIndex) { return masLocations.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::Init(void)
{
	mcFiles.Init();
	mapcSymbols.Init();
	mcKeys.Init();
	mcLocations.Init();
	mcSharedPlaces.Init();
	masBaseLinks.Init();
	masVirtuals.Init();
	masSuppressions.Init();
	masThreadMarks.Init();
	masFindings.Init();
	mcBodies.Init();
	mcHierarchyKeys.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::Kill(void)
{
	size				i;
	CCPPIndexSymbol*	pcSymbol;

	mcHierarchyKeys.Kill();
	mcBodies.Kill();
	KillIndexFindings(&masFindings);
	KillIndexThreadMarks(&masThreadMarks);
	KillIndexSuppressions(&masSuppressions);
	masVirtuals.Kill();
	masBaseLinks.Kill();
	mcSharedPlaces.Kill();
	mcLocations.Kill();
	mcKeys.Kill();
	for (i = 0; i < mapcSymbols.NumElements(); i++)
	{
		pcSymbol = mapcSymbols.GetPtr(i);
		SafeKill(pcSymbol);
	}
	mapcSymbols.Kill();
	mcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIndexSuppressions(CArrayIndexSuppressions* pasSuppressions)
{
	size	i;

	for (i = 0; i < pasSuppressions->NumElements(); i++)
	{
		pasSuppressions->Get(i)->szNames.Kill();
	}
	pasSuppressions->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIndexThreadMarks(CArrayIndexThreadMarks* pasMarks)
{
	size	i;

	for (i = 0; i < pasMarks->NumElements(); i++)
	{
		pasMarks->Get(i)->szThread.Kill();
	}
	pasMarks->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIndexFindings(CArrayIndexFindings* pasFindings)
{
	size	i;

	for (i = 0; i < pasFindings->NumElements(); i++)
	{
		pasFindings->Get(i)->szMessage.Kill();
		pasFindings->Get(i)->szCheck.Kill();
	}
	pasFindings->Kill();
}


//The macros of BaseLib's ThreadRole.h, by ECPPThreadMark, and the prefix THREAD_NAME puts on a thread's name.
static const char*	gaszCPPThreadMarks[CPPTM_NumMarks] = { "THREAD_ROLE", "THREAD_RUNS", "THREAD_WAITS", "THREAD_ON", "THREAD_RESUMES" };
#define CPP_THREAD_NAME_PREFIX			"SThreadName_"
#define CPP_THREAD_NAME_PREFIX_LENGTH	12


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetCPPThreadMarkName(ECPPThreadMark eKind)
{
	if ((eKind < 0) || (eKind >= CPPTM_NumMarks))
	{
		return NULL;
	}
	return gaszCPPThreadMarks[eKind];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::Init(void)
{
	masEntries.Init();
	mcKeys.Init();
	maiKinds.Init();
	mcFiles.Init();
	miContainer = -1;
	maiBaseLinks.Init();
	maiVirtuals.Init();
	masSuppressions.Init();
	masThreadMarks.Init();
	masFindings.Init();
	mcBodies.Init();
	mcCachedKeys.Init();
	mpcLastFile = NULL;
	miLastFile = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::Kill(void)
{
	mcCachedKeys.Kill();
	mcBodies.Kill();
	KillIndexFindings(&masFindings);
	KillIndexThreadMarks(&masThreadMarks);
	KillIndexSuppressions(&masSuppressions);
	maiVirtuals.Kill();
	maiBaseLinks.Kill();
	mcFiles.Kill();
	maiKinds.Kill();
	mcKeys.Kill();
	masEntries.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name of the symbol szKey at a token's place.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::Add(const char* szKey, ECPPSymbolKind eKind, SPreprocessedToken* psSource, ECPPIndexRole eRole, uint16 uiFlags, ECPPUsageType eUsage)
{
	AddEntry(AddKey(szKey, eKind), psSource, eRole, uiFlags, eUsage);
}


//////////////////////////////////////////////////////////////////////////
//
// A name of the unit's key iKey (from AddKey) at a token's place, used as
// eUsage says.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::AddEntry(int iKey, SPreprocessedToken* psSource, ECPPIndexRole eRole, uint16 uiFlags, ECPPUsageType eUsage)
{
	SCPPIndexEntry*	psEntry;
	int				iFile;

	iFile = AddFile(psSource->pcFile);
	psEntry = masEntries.Add();
	psEntry->uiKey = (uint32)iKey;
	psEntry->uiFile = (uint32)iFile;
	psEntry->iLine = psSource->iLine;
	psEntry->iColumn = psSource->iColumn;
	psEntry->iLength = (int32)psSource->uiLength;
	psEntry->uiRole = (uint8)eRole;
	psEntry->uiFlags = uiFlags;
	psEntry->uiUsage = (uint8)eUsage;
	psEntry->iContainer = miContainer;
	psEntry->bKeptIndexed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The entries from uiFirst on marked as gathered even in a file another
// unit indexed (bKeptIndexed).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::KeepIndexed(size uiFirst)
{
	size	i;

	for (i = uiFirst; i < masEntries.NumElements(); i++)
	{
		masEntries.Get(i)->bKeptIndexed = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A reference to szKey in a page (szPage, a Markdown file, not one of the
// unit's sources), a place of usage CPPUT_Documentation in no container:
// HCP65-IDE's CWorkspaceIndex::AddPagePlace adds each of a page's.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::AddDocumentationPlace(const char* szKey, ECPPSymbolKind eKind, const char* szPage, int32 iLine, int32 iColumn, int32 iLength)
{
	SCPPIndexEntry*	psEntry;
	bool			bAdded;

	psEntry = masEntries.Add();
	psEntry->uiKey = (uint32)AddKey(szKey, eKind);
	psEntry->uiFile = (uint32)mcFiles.FindOrAddIndex(szPage, &bAdded);
	psEntry->iLine = iLine;
	psEntry->iColumn = iColumn;
	psEntry->iLength = iLength;
	psEntry->uiRole = CPPIR_Reference;
	psEntry->uiFlags = 0;
	psEntry->uiUsage = CPPUT_Documentation;
	psEntry->iContainer = -1;
	psEntry->bKeptIndexed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of szKey in the unit's keys, added if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndexUnit::AddKey(const char* szKey, ECPPSymbolKind eKind)
{
	size	uiKey;
	bool	bAdded;

	uiKey = mcKeys.FindOrAddIndex(szKey, &bAdded);
	if (bAdded)
	{
		maiKinds.Add((int)eKind);
	}
	return (int)uiKey;
}


//////////////////////////////////////////////////////////////////////////
//
// The names added next are in the class or function with szKey, NULL for
// neither: where Find Usages groups them.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::SetContainer(const char* szKey, ECPPSymbolKind eKind)
{
	miContainer = szKey ? AddKey(szKey, eKind) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The class szClass has szBase as a base class, as pcFile (the class's
// definition's) says.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::AddBase(const char* szClass, ECPPSymbolKind eClassKind, const char* szBase, ECPPSymbolKind eBaseKind, CSourceFile* pcFile)
{
	maiBaseLinks.Add(AddKey(szClass, eClassKind));
	maiBaseLinks.Add(AddKey(szBase, eBaseKind));
	maiBaseLinks.Add(AddFile(pcFile));
}


//////////////////////////////////////////////////////////////////////////
//
// The member function szFunction is declared virtual, override or final
// in pcFile.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::AddVirtual(const char* szFunction, ECPPSymbolKind eKind, CSourceFile* pcFile)
{
	maiVirtuals.Add(AddKey(szFunction, eKind));
	maiVirtuals.Add(AddFile(pcFile));
}


//////////////////////////////////////////////////////////////////////////
//
// The index of pcFile in the unit's files, added if it isn't there.
// Names come a file at a time: the last file's index is kept.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndexUnit::AddFile(CSourceFile* pcFile)
{
	if (pcFile != mpcLastFile)
	{
		mpcLastFile = pcFile;
		miLastFile = (int)mcFiles.FindOrAddIndex(pcFile->FullName());
	}
	return miLastFile;
}


//////////////////////////////////////////////////////////////////////////
//
// What the check szCheck found at a place of pcFile (0 based), kept for it
// (SCPPIndexFinding).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndexUnit::AddFinding(CSourceFile* pcFile, int32 iLine, int32 iColumn, const char* szCheck, const char* szMessage)
{
	SCPPIndexFinding*	psFinding;

	psFinding = masFindings.Add();
	psFinding->uiFile = (uint32)AddFile(pcFile);
	psFinding->iLine = iLine;
	psFinding->iColumn = iColumn;
	psFinding->szCheck.Init(szCheck);
	psFinding->szMessage.Init(szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// Every name a parsed translation unit's files declare or use, gathered
// and merged.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnitChecks* pcChecks)
{
	CCPPIndexUnit	cUnit;

	cUnit.Init();
	Gather(pcTokeniser, pcTree, &cUnit, pcPass, NULL, pcChecks);
	Merge(&cUnit);
	cUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every name a parsed translation unit's files declare or use, put in
// pcDest.  It touches no index so units can be gathered on several
// threads at once.  A name a macro's body gives an expansion is a
// reference at the body's token in the #define (CPPIF_MACRO_BODY), of
// what the expansion resolved it to; what a body
// declares is declared where the macro was used instead: a class named
// by a macro, class ARRAY_BLOCK (as BaseLib's arrays were), there
// (CPPIF_MACRO).  With a semantic pass (NULL
// for none) the names it resolved are what it says: the members o.Init()
// and p->miCount name, and the overloads calls call - each of them, for a
// name in a template's body that its instances resolve differently.
// pcChecks (NULL for none) check the unit too, and their findings are put
// in pcDest (CCPPIndexUnitChecks).
//
//////////////////////////////////////////////////////////////////////////
//noinspection LongFunction, CoChange: one pass over a unit, a step for each record the index keeps, changed with the records' merging and printing as each record is added; its split is its own change, not step 11's line.
void CCPPIndex::Gather(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPSemanticPass* pcPass, CCPPIndexedFiles* pcIndexed, CCPPIndexUnitChecks* pcChecks)
{
	CCPPSymbolKey			cKeys;
	CArrayIndexTokens		asTokens;
	size					i;
	size					uiNumTokens;
	size					uiEntries;
	CCPPToken*				pcToken;
	SPreprocessedToken*		psSource;
	SCPPTokenSymbol*		psSymbol;
	SCPPResolvedName*		psResolved;
	SPreprocessedToken		sMacroUse;
	uint16					uiFlags;
	CCPPSyntax*				pcContainer;
	CChars					szContainer;
	ECPPSymbolKind			eContainerKind;
	CSourceFile*			pcLastFile;
	bool					bLastIndexed;
	SCPPUsageContext		sContext;
	size					uiFirstEntry;
	bool					bBody;

	uiNumTokens = pcTokeniser->NumTokens();
	pcLastFile = NULL;
	bLastIndexed = false;
	asTokens.Init();
	asTokens.GrowToAtLeastNumElements(uiNumTokens, true, 0);
	if (pcTree->GetRoot())
	{
		FindNames(pcTokeniser, pcTree->GetRoot(), &asTokens, false, false);
		FindContainers(pcTree->GetRoot(), &asTokens);
		sContext.eScope = CPPUS_Namespace;
		sContext.bExpression = false;
		sContext.bTemplateArgument = false;
		FindUsageTypes(pcTree->GetRoot(), &asTokens, &sContext);
	}

	cKeys.Init(pcTokeniser, pcTree);
	if (pcTree->GetRoot())
	{
		FindHierarchy(pcTokeniser, &cKeys, pcTree, pcTree->GetRoot(), pcDest);
	}
	pcContainer = NULL;
	szContainer.Init();
	pcDest->SetContainer(NULL, CPPSK_Class);
	uiFirstEntry = pcDest->masEntries.NumElements();

	//The macros first: where a macro declares a class (ARRAY_BLOCK), the text there is the macro's name.
	GatherMacros(pcTokeniser, pcDest, pcIndexed);
	GatherSuppressions(pcTokeniser, pcTree, pcDest, pcIndexed);
	CCPPIndexBodies::Gather(pcTokeniser, pcTree, pcDest, pcIndexed);

	for (i = 0; i < uiNumTokens; i++)
	{
		pcToken = pcTokeniser->Get(i);
		if (!pcToken->IsIdentifier())
		{
			continue;
		}
		psSymbol = pcTree->GetTokenSymbol((int)i);
		psResolved = pcPass ? pcPass->GetResolved((int)i) : NULL;
		if (!psResolved && ((psSymbol == NULL) || (psSymbol->pcSymbol == NULL) || ((psSymbol->uiRole != CPPTR_Declaration) && (psSymbol->uiRole != CPPTR_Reference))))
		{
			continue;
		}
		psSource = pcTokeniser->GetSource(pcToken);
		if (psSource->pcFile == NULL)
		{
			continue;
		}
		uiFlags = 0;
		bBody = false;
		if (psSource->iExpansion != -1)
		{
			if (!psResolved && (psSymbol->uiRole == CPPTR_Declaration))
			{
				if (!GetMacroUse(pcTokeniser, psSource, &sMacroUse))
				{
					continue;
				}
				psSource = &sMacroUse;
				uiFlags = CPPIF_MACRO;
			}
			else if (psSource->uiFlags & PTF_OUTPUT_TEXT)
			{
				//Made by ## pasting: its place is its left part's, whose text isn't the name.
				continue;
			}
			else
			{
				//The token is the body's, in the #define (an argument's tokens are where the macro was used).
				bBody = true;
				uiFlags = CPPIF_MACRO_BODY;
			}
		}

		//A file another unit indexed (a header) has the same names here; tokens come a file at a time.  But the names the
		//semantic pass resolved are kept: a template's code is only typed where it is instantiated, which may not be in
		//the unit that indexed its header.  So are a macro body's: what it names is known where it is expanded.
		if (pcIndexed && !psResolved && !bBody)
		{
			if (psSource->pcFile != pcLastFile)
			{
				pcLastFile = psSource->pcFile;
				bLastIndexed = pcIndexed->IsIndexed(pcLastFile);
			}
			if (bLastIndexed)
			{
				continue;
			}
		}

		//Each name is in its innermost class or function, the same as the name before it most often.
		if (asTokens.Get(i)->pcContainer != pcContainer)
		{
			pcContainer = asTokens.Get(i)->pcContainer;
			szContainer.Clear();
			if (pcContainer && GetContainerKey(&cKeys, pcTree, pcContainer, &szContainer, &eContainerKind))
			{
				pcDest->SetContainer(szContainer.Text(), eContainerKind);
			}
			else
			{
				pcDest->SetContainer(NULL, CPPSK_Class);
			}
		}

		uiEntries = pcDest->masEntries.NumElements();
		if (psResolved && asTokens.Get(i)->bTemplate && IsResolvedAsBound(psSymbol, psResolved, pcPass))
		{
			//In a template's body, a name its definition found that every instance resolved the same: the body's own
			//reference, not an instance's.
			GatherResolved(&cKeys, psResolved, psSource, (uint16)(uiFlags | (asTokens.Get(i)->bWriteRead ? CPPIF_WRITE_READ : 0)), (ECPPUsageType)asTokens.Get(i)->uiUsage, pcDest);
		}
		else if (psResolved)
		{
			//In a template's body, a reference of what it resolved to in each instance.
			for (; psResolved; psResolved = pcPass->GetNextResolved(psResolved))
			{
				GatherResolved(&cKeys, psResolved, psSource, (uint16)(uiFlags | (asTokens.Get(i)->bTemplate ? CPPIF_INSTANCE : 0) | (asTokens.Get(i)->bWriteRead ? CPPIF_WRITE_READ : 0)), (ECPPUsageType)asTokens.Get(i)->uiUsage, pcDest);
			}
		}
		else
		{
			if (asTokens.Get(i)->bCLinkage && (psSymbol->uiRole == CPPTR_Declaration))
			{
				uiFlags |= CPPIF_C_LINKAGE;
			}
			if (asTokens.Get(i)->bInternal && (psSymbol->uiRole == CPPTR_Declaration))
			{
				uiFlags |= CPPIF_INTERNAL;
			}
			if (asTokens.Get(i)->bWriteRead)
			{
				uiFlags |= CPPIF_WRITE_READ;
			}
			if (asTokens.Get(i)->bPrivate && (psSymbol->uiRole == CPPTR_Declaration))
			{
				uiFlags |= CPPIF_PRIVATE;
			}
			GatherToken(&cKeys, psSymbol, asTokens.Get(i), psSource, uiFlags, pcDest);
		}
		if (psResolved || bBody)
		{
			pcDest->KeepIndexed(uiEntries);
		}
	}
	pcDest->SetContainer(NULL, CPPSK_Class);

	//After the names, as a mark is of the symbol its declaration declares.
	GatherThreadMarks(pcTokeniser, pcTree, &asTokens, uiFirstEntry, pcDest, pcIndexed);
	if (pcChecks)
	{
		pcChecks->CheckUnit(pcTokeniser, pcTree, pcPass, pcDest, pcIndexed);
	}
	szContainer.Kill();
	cKeys.Kill();
	asTokens.Kill();
}


//The walk for the node a //noinspection comment applies to (FindSuppressed).
class CCPPIndexSuppressedChildren : public CCPPSyntaxChildVisitor
{
public:
	int32			miToken;
	CCPPSyntax*		mpcFound;

	void	Visit(CCPPSyntax* pcChild) override	{ if (mpcFound == NULL) { mpcFound = CCPPIndex::FindSuppressed(pcChild, miToken, false); } }
};


//////////////////////////////////////////////////////////////////////////
//
// The //noinspection comments of the files the unit's tokens are from
// (those another unit indexed first left out), each with the
// declaration or statement it applies to (GatherSuppression).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherSuppressions(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CArrayTemplatePtr<CSourceFile>	apcFiles;
	CSourceFile*					pcFile;
	CSourceFile*					pcLastFile;
	CArrayPPComments*				pacComments;
	SPPComment*						psComment;
	CChars							szNames;
	size							i;
	size							j;

	if (pcTree->GetRoot() == NULL)
	{
		return;
	}
	apcFiles.Init();
	pcLastFile = NULL;
	for (i = 0; i < pcTokeniser->NumTokens(); i++)
	{
		pcFile = pcTokeniser->GetSource(pcTokeniser->Get(i))->pcFile;
		if ((pcFile != NULL) && (pcFile != pcLastFile))
		{
			pcLastFile = pcFile;
			if (apcFiles.Find(pcFile) == ARRAY_ELEMENT_NOT_FOUND)
			{
				apcFiles.Add(pcFile);
			}
		}
	}

	for (i = 0; i < apcFiles.NumElements(); i++)
	{
		pcFile = apcFiles.GetPtr(i);
		if (pcIndexed && pcIndexed->IsIndexed(pcFile))
		{
			continue;
		}
		pacComments = pcFile->GetComments();
		for (j = 0; j < pacComments->NumElements(); j++)
		{
			psComment = pacComments->Get(j);
			szNames.Init();
			if (ReadSuppressedNames(pcFile->GetContents() + psComment->iStart, psComment->iLength, &szNames))
			{
				GatherSuppression(pcTokeniser, pcTree, pcFile, szNames.Text(), psComment->iStart + psComment->iLength, pcDest);
			}
			szNames.Kill();
		}
	}
	apcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names of a "//noinspection A, B" comment, joined by commas, in
// *pszDest, and in *piEnd, if given, the offset after the last of them,
// where another could be added.  False if the comment isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::ReadSuppressedNames(const char* szComment, int32 iLength, CChars* pszDest, int32* piEnd)
{
	int32	i;
	int32	iName;

	if ((iLength < 2) || (szComment[0] != '/') || (szComment[1] != '/'))
	{
		return false;
	}
	i = 2;
	while ((i < iLength) && ((szComment[i] == ' ') || (szComment[i] == '\t')))
	{
		i++;
	}
	if ((iLength - i < 13) || (strncmp(&szComment[i], "noinspection", 12) != 0) || ((szComment[i + 12] != ' ') && (szComment[i + 12] != '\t')))
	{
		return false;
	}
	i += 12;
	for (;;)
	{
		while ((i < iLength) && ((szComment[i] == ' ') || (szComment[i] == '\t')))
		{
			i++;
		}
		iName = i;
		while ((i < iLength) && IsAsciiNameCharacter(szComment[i]))
		{
			i++;
		}
		if (i == iName)
		{
			break;
		}
		if (!pszDest->Empty())
		{
			pszDest->Append(',');
		}
		pszDest->Append(&szComment[iName], i - iName);
		if (piEnd)
		{
			*piEnd = i;
		}
		while ((i < iLength) && ((szComment[i] == ' ') || (szComment[i] == '\t')))
		{
			i++;
		}
		if ((i >= iLength) || (szComment[i] != ','))
		{
			break;
		}
		i++;
	}
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// The comment ending at iEnd (a byte offset in pcFile) applies to the
// outermost declaration or statement whose first token is the file's
// next token, as far as its last token in the file.  A token a macro
// made is where the macro is used, so a comment above SafeKill(p);
// applies to the statement the macro wrote, from the macro's name.  One
// before a closing } applies to the }: what is found at a function's end
// is there.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherSuppression(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CSourceFile* pcFile, const char* szNames, int32 iEnd, CCPPIndexUnit* pcDest)
{
	int						iLine;
	int						iColumn;
	size					i;
	int32					iFirst;
	SPreprocessedToken*		psSource;
	SPreprocessedToken*		psLast;
	SPreprocessedToken		sUse;
	SCPPIndexSuppression*	psSuppression;

	if (!pcFile->GetLineAndColumn((size)iEnd, &iLine, &iColumn))
	{
		return;
	}
	iFirst = -1;
	psSource = NULL;
	for (i = 0; i < pcTokeniser->NumTokens(); i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if (psSource->iExpansion != -1)
		{
			if (!GetMacroUse(pcTokeniser, psSource, &sUse))
			{
				continue;
			}
			psSource = &sUse;
		}
		if ((psSource->pcFile == pcFile) && ((psSource->iLine > iLine) || ((psSource->iLine == iLine) && (psSource->iColumn >= iColumn))))
		{
			iFirst = (int32)i;
			break;
		}
	}
	if (iFirst < 0)
	{
		return;
	}
	if (FindAppliedTo(pcTokeniser, pcTree, pcFile, iFirst, &psLast) == NULL)
	{
		if (!pcTokeniser->Get((size)iFirst)->Is(CT_CloseCurlyBracket))
		{
			return;
		}
		psLast = psSource;
	}
	//A statement that is all a macro's, with nothing of its use written inside it, ends where it starts.
	if ((psLast->pcFile != pcFile) || (psLast->iExpansion != -1) || (psLast->iLine < psSource->iLine) || ((psLast->iLine == psSource->iLine) && (psLast->iColumn < psSource->iColumn)))
	{
		psLast = psSource;
	}

	psSuppression = pcDest->masSuppressions.Add();
	psSuppression->uiFile = (uint32)pcDest->AddFile(pcFile);
	psSuppression->iFirstLine = psSource->iLine;
	psSuppression->iFirstColumn = psSource->iColumn;
	psSuppression->iLastLine = psLast->iLine;
	psSuppression->iLastColumn = psLast->iColumn;
	psSuppression->szNames.Init(szNames);
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost declaration or statement whose first token is iFirst (one
// written in pcFile), and in *ppsLast its last token in the file (one a
// macro made is skipped).  NULL if none starts there.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPIndex::FindAppliedTo(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CSourceFile* pcFile, int32 iFirst, SPreprocessedToken** ppsLast)
{
	CCPPSyntax*				pcNode;
	SPreprocessedToken*		psFirst;
	SPreprocessedToken*		psLast;
	int32					iLast;

	pcNode = FindSuppressed(pcTree->GetRoot(), iFirst, true);
	if (pcNode == NULL)
	{
		return NULL;
	}
	psFirst = pcTokeniser->GetSource(pcTokeniser->Get((size)iFirst));
	psLast = psFirst;
	for (iLast = pcNode->miLastToken; iLast > iFirst; iLast--)
	{
		psLast = pcTokeniser->GetSource(pcTokeniser->Get((size)iLast));
		if ((psLast->pcFile == pcFile) && (psLast->iExpansion == -1))
		{
			break;
		}
		psLast = psFirst;
	}
	*ppsLast = psLast;
	return pcNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost node under pcNode (or pcNode itself, unless it is the
// root) whose first token is iToken, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPIndex::FindSuppressed(CCPPSyntax* pcNode, int32 iToken, bool bRoot)
{
	CCPPIndexSuppressedChildren	cChildren;

	if (!bRoot)
	{
		if (pcNode->miFirstToken == iToken)
		{
			return pcNode;
		}
		if ((pcNode->miFirstToken > iToken) || (pcNode->miLastToken < iToken))
		{
			return NULL;
		}
	}
	cChildren.miToken = iToken;
	cChildren.mpcFound = NULL;
	pcNode->VisitFields(&cChildren);
	return cChildren.mpcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The expansion iExpansion is in that was written in the source text: the
// macro use a token a macro made comes from.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetOutermostExpansion(CPreprocessedTokens* pcSource, int32 iExpansion)
{
	SMacroExpansion*	psExpansion;

	for (;;)
	{
		psExpansion = pcSource->GetExpansion((size)iExpansion);
		if (psExpansion->iParent < 0)
		{
			return iExpansion;
		}
		iExpansion = psExpansion->iParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ThreadRole.h marks of the files the unit's tokens are from (those
// another unit indexed first left out): each a macro use whose tokens are
// together in the unit (GatherThreadMark).  Called once the unit's names
// are gathered, from uiFirstEntry on.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherThreadMarks(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CArrayIndexTokens* pasTokens, size uiFirstEntry, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CPreprocessedTokens*	pcSource;
	SPreprocessedToken*		psSource;
	SMacroExpansion*		psExpansion;
	CSourceFile*			pcLastFile;
	bool					bLastIndexed;
	int32					iExpansion;
	int						iKind;
	size					i;
	size					uiEnd;

	pcSource = pcTokeniser->mpcSource;
	if ((pcSource == NULL) || (pcTree->GetRoot() == NULL))
	{
		return;
	}
	pcLastFile = NULL;
	bLastIndexed = false;
	i = 0;
	while (i < pcTokeniser->NumTokens())
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if (psSource->iExpansion < 0)
		{
			i++;
			continue;
		}
		iExpansion = GetOutermostExpansion(pcSource, psSource->iExpansion);
		psExpansion = pcSource->GetExpansion((size)iExpansion);
		iKind = FindThreadMarkKind(psExpansion);
		if ((iKind < 0) || (psExpansion->pcFile == NULL))
		{
			i++;
			continue;
		}
		for (uiEnd = i + 1; uiEnd < pcTokeniser->NumTokens(); uiEnd++)
		{
			psSource = pcTokeniser->GetSource(pcTokeniser->Get(uiEnd));
			if ((psSource->iExpansion < 0) || (GetOutermostExpansion(pcSource, psSource->iExpansion) != iExpansion))
			{
				break;
			}
		}
		if (pcIndexed && (psExpansion->pcFile != pcLastFile))
		{
			pcLastFile = psExpansion->pcFile;
			bLastIndexed = pcIndexed->IsIndexed(pcLastFile);
		}
		if (!pcIndexed || !bLastIndexed)
		{
			GatherThreadMark(pcTokeniser, pcTree, pasTokens, uiFirstEntry, i, uiEnd, (ECPPThreadMark)iKind, psExpansion, pcDest);
		}
		i = uiEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ECPPThreadMark of the macro psExpansion expands, -1 if it isn't one
// of ThreadRole.h's marks.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndex::FindThreadMarkKind(SMacroExpansion* psExpansion)
{
	size	i;

	i = FindStringInList(psExpansion->szName, psExpansion->uiNameLength, gaszCPPThreadMarks, CPPTM_NumMarks);
	return (i != ARRAY_ELEMENT_NOT_FOUND) ? (int)i : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The mark expanded into the tokens uiFirst to uiEnd (not included): its
// thread is the name pasted onto SThreadName_, and it applies to the
// declaration whose first token is the next written in its file after it,
// passing semicolons (its own) and what macros make (another mark).  One
// no declaration follows marks nothing, and is kept for the check to
// report.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherThreadMark(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CArrayIndexTokens* pasTokens, size uiFirstEntry, size uiFirst, size uiEnd, ECPPThreadMark eKind, SMacroExpansion* psExpansion, CCPPIndexUnit* pcDest)
{
	SPreprocessedToken*		psSource;
	SPreprocessedToken*		psThread;
	SPreprocessedToken*		psFirst;
	SPreprocessedToken*		psLast;
	SCPPIndexThreadMark*	psMark;
	CSourceFile*			pcFile;
	size					i;
	int32					iFirst;

	psThread = NULL;
	for (i = uiFirst; i < uiEnd; i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if (psSource->IsIdentifier() && (psSource->uiLength > CPP_THREAD_NAME_PREFIX_LENGTH) && (strncmp(psSource->szText, CPP_THREAD_NAME_PREFIX, CPP_THREAD_NAME_PREFIX_LENGTH) == 0))
		{
			psThread = psSource;
			break;
		}
	}
	if (psThread == NULL)
	{
		return;
	}

	pcFile = psExpansion->pcFile;
	iFirst = -1;
	psFirst = NULL;
	for (i = uiEnd; i < pcTokeniser->NumTokens(); i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if ((psSource->pcFile != pcFile) || (psSource->iExpansion != -1))
		{
			continue;
		}
		if ((psSource->uiLength == 1) && (psSource->szText[0] == ';'))
		{
			continue;
		}
		iFirst = (int32)i;
		psFirst = psSource;
		break;
	}
	psMark = pcDest->masThreadMarks.Add();
	psMark->uiFile = (uint32)pcDest->AddFile(pcFile);
	psMark->iLine = psExpansion->iLine;
	psMark->iColumn = psExpansion->iColumn;
	psMark->uiKind = (uint8)eKind;
	psMark->bInBody = false;
	psMark->szThread.Init(psThread->szText + CPP_THREAD_NAME_PREFIX_LENGTH, 0, psThread->uiLength - CPP_THREAD_NAME_PREFIX_LENGTH);
	if ((iFirst >= 0) && (FindAppliedTo(pcTokeniser, pcTree, pcFile, iFirst, &psLast) != NULL))
	{
		psMark->iFirstLine = psFirst->iLine;
		psMark->iFirstColumn = psFirst->iColumn;
		psMark->iLastLine = psLast->iLine;
		psMark->iLastColumn = psLast->iColumn;
		psMark->iSymbol = FindMarkedKey(pasTokens, uiFirstEntry, iFirst, psMark, pcDest);
	}
	else
	{
		//No declaration follows it (a class's or a body's } does, or the file ends): it marks nothing, kept at its own
		//place for the check to report.
		psMark->iFirstLine = psExpansion->iLine;
		psMark->iFirstColumn = psExpansion->iColumn;
		psMark->iLastLine = psExpansion->iLine;
		psMark->iLastColumn = psExpansion->iColumn;
		psMark->iSymbol = (iFirst >= 0) ? FindMarkedKey(pasTokens, uiFirstEntry, iFirst, psMark, pcDest) : -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The key of what psMark's declaration declares, iFirst its first token:
// the first name declared or defined in its place.  -1 if none is, or if
// the mark is in a function's body (where it would mark a statement or a
// local), which it is said to be.
//
//////////////////////////////////////////////////////////////////////////
int32 CCPPIndex::FindMarkedKey(CArrayIndexTokens* pasTokens, size uiFirstEntry, int32 iFirst, SCPPIndexThreadMark* psMark, CCPPIndexUnit* pcDest)
{
	CCPPSyntax*			pcContainer;
	SCPPIndexEntry*		psEntry;
	size				i;

	pcContainer = pasTokens->Get((size)iFirst)->pcContainer;
	if (pcContainer && (pcContainer->GetKind() == CPPS_FunctionDefinition) && (pcContainer->miFirstToken < iFirst))
	{
		psMark->bInBody = true;
		return -1;
	}

	for (i = uiFirstEntry; i < pcDest->masEntries.NumElements(); i++)
	{
		psEntry = pcDest->masEntries.Get(i);
		if ((psEntry->uiFile != psMark->uiFile) || ((psEntry->uiRole != CPPIR_Declaration) && (psEntry->uiRole != CPPIR_Definition)) || (pcDest->maiKinds.GetValue(psEntry->uiKey) == CPPSK_Macro))
		{
			continue;
		}
		if ((psEntry->iLine < psMark->iFirstLine) || ((psEntry->iLine == psMark->iFirstLine) && (psEntry->iColumn < psMark->iFirstColumn)))
		{
			continue;
		}
		if ((psEntry->iLine > psMark->iLastLine) || ((psEntry->iLine == psMark->iLastLine) && (psEntry->iColumn > psMark->iLastColumn)))
		{
			continue;
		}
		return (int32)psEntry->uiKey;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexBodies* CCPPIndex::GetBodies(void)
{
	return &mcBodies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndex::NumSuppressions(void) const
{
	return masSuppressions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexSuppression* CCPPIndex::GetSuppression(size uiIndex)
{
	return masSuppressions.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndex::NumFindings(void) const
{
	return masFindings.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexFinding* CCPPIndex::GetFinding(size uiIndex)
{
	return masFindings.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndex::NumThreadMarks(void) const
{
	return masThreadMarks.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexThreadMark* CCPPIndex::GetThreadMark(size uiIndex)
{
	return masThreadMarks.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The macros: each place the preprocessor saw a macro's name written
// (SMacroPlace) is a place of the macro's symbol, "#NAME" (one symbol
// for a name, every #define of it a definition).  A place is added once
// for a macro, however many expansions put it there; a file another unit
// indexed is left out as Gather leaves its names out, but for a use an
// expansion rescanned in a macro's body (bBody).  A name made by ##
// pasting is placed at the macro use that made it, flagged CPPIF_MACRO
// (its name is made by a macro there).  No macro is in a class or a
// function.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherMacros(CCPPTokeniser* pcTokeniser, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CPreprocessedTokens*		pcSource;
	SMacroPlace*				psPlace;
	SPreprocessedToken			sName;
	CHashMapLongTemplate<int32>	cSeen;
	CChars						szKey;
	CSourceFile*				pcLastFile;
	bool						bLastIndexed;
	int64						lliPlace;
	int32*						piSeen;		//The place's last entry.
	int32						iEntry;
	int							iFile;
	int							iKey;
	size						i;
	ECPPIndexRole				eRole;
	ECPPUsageType				eUsage;

	pcSource = pcTokeniser->mpcSource;
	if ((pcSource == NULL) || (pcSource->NumMacroPlaces() == 0))
	{
		return;
	}
	cSeen.Init();
	szKey.Init();
	pcLastFile = NULL;
	bLastIndexed = false;
	for (i = 0; i < pcSource->NumMacroPlaces(); i++)
	{
		psPlace = pcSource->GetMacroPlace(i);
		if (psPlace->pcFile == NULL)
		{
			continue;
		}
		if (pcIndexed)
		{
			if (psPlace->pcFile != pcLastFile)
			{
				pcLastFile = psPlace->pcFile;
				bLastIndexed = pcIndexed->IsIndexed(pcLastFile);
			}
			if (bLastIndexed && !psPlace->bBody)
			{
				//A use in a body an expansion rescanned is kept, as a body's names are (Gather): the unit that indexed
				//the file may not have expanded the macro, or not with the macro it uses defined.
				continue;
			}
		}
		szKey.Clear();
		szKey.Append('#');
		szKey.Append(psPlace->szName, psPlace->uiNameLength);
		iKey = pcDest->AddKey(szKey.Text(), CPPSK_Macro);

		//The same macro at a place again (another expansion of the macro whose body it is in) adds nothing.  Another
		//at it (a pasted name, at the use that made it) goes on to the index, which keeps each symbol's place once.
		iFile = pcDest->AddFile(psPlace->pcFile);
		lliPlace = GetCPPIndexLocationKey((uint32)iFile, psPlace->iLine, psPlace->iColumn);
		piSeen = cSeen.Get(lliPlace);
		if (piSeen && (pcDest->masEntries.Get((size)*piSeen)->uiKey == (uint32)iKey))
		{
			if (psPlace->bBody)
			{
				//Kept from now on, as it is in a unit that finds the file indexed and has only this use of it.
				pcDest->masEntries.Get((size)*piSeen)->bKeptIndexed = true;
			}
			continue;
		}
		iEntry = (int32)pcDest->masEntries.NumElements();
		cSeen.Put(lliPlace, &iEntry);

		sName.Init(PTK_Identifier, psPlace->szName, psPlace->uiPlaceLength, psPlace->pcFile, psPlace->iLine, psPlace->iColumn);
		switch (psPlace->uiKind)
		{
		case MPK_Definition:
			eRole = CPPIR_Definition;
			eUsage = CPPUT_Other;
			break;
		case MPK_Undefinition:
			eRole = CPPIR_Reference;
			eUsage = CPPUT_MacroUndef;
			break;
		case MPK_Test:
			eRole = CPPIR_Reference;
			eUsage = CPPUT_MacroTest;
			break;
		default:
			eRole = CPPIR_Reference;
			eUsage = CPPUT_MacroUse;
			break;
		}
		pcDest->AddEntry(iKey, &sName, eRole, psPlace->bPasted ? CPPIF_MACRO : 0, eUsage);
		if (psPlace->bBody)
		{
			pcDest->KeepIndexed(pcDest->masEntries.NumElements() - 1);
		}
	}
	szKey.Kill();
	cSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A gathered unit's names added to the index.  A header's names are
// seen again by every unit that includes it; a place a symbol already
// has is skipped.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::Merge(CCPPIndexUnit* pcUnit)
{
	Merge(pcUnit, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A gathered unit's names added to the index, but what it gathered in a
// file paiSkipped says (by the unit's index of it, nonzero) another unit
// gave the index: as if this unit had been gathered with a
// CCPPIndexedFiles saying so (its places but those kept even so,
// bKeptIndexed, its suppressions, marks and bodies; the bases and
// virtuals are gathered in every file).  With paiSkipped only the
// symbols what is kept names are made (AddKeptSymbols), so the index is
// the same whichever units gathered a header as well (units indexed on
// threads, merged in order: CWorkspaceIndex::MergeJobs).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::Merge(CCPPIndexUnit* pcUnit, CArrayInt* paiSkipped)
{
	CArrayInt			aiSymbols;
	CArrayInt			aiFiles;
	size				i;
	SCPPIndexEntry*		psEntry;
	SCPPIndexLocation	sLocation;
	int					iSymbol;
	int					iClass;
	int					iBase;
	size				j;
	uint32				uiFile;
	SCPPIndexSuppression*	psSuppression;
	SCPPIndexSuppression*	psUnitSuppression;
	SCPPIndexThreadMark*	psMark;
	SCPPIndexThreadMark*	psUnitMark;

	aiSymbols.Init();
	if (paiSkipped == NULL)
	{
		for (i = 0; i < pcUnit->mcKeys.NumElements(); i++)
		{
			aiSymbols.Add(GetSymbolIndex(pcUnit->mcKeys.GetKey(i), (ECPPSymbolKind)pcUnit->maiKinds.GetValue(i)));
		}
	}
	else
	{
		AddKeptSymbols(pcUnit, paiSkipped, &aiSymbols);
	}
	aiFiles.Init();
	for (i = 0; i < pcUnit->mcFiles.NumElements(); i++)
	{
		aiFiles.Add((int)GetFileIndex(pcUnit->mcFiles.GetKey(i)));
	}

	for (i = 0; i < pcUnit->masEntries.NumElements(); i++)
	{
		psEntry = pcUnit->masEntries.Get(i);
		if ((paiSkipped != NULL) && (paiSkipped->GetValue(psEntry->uiFile) != 0) && !psEntry->bKeptIndexed)
		{
			continue;
		}
		iSymbol = aiSymbols.GetValue(psEntry->uiKey);
		sLocation.uiFile = (uint32)aiFiles.GetValue(psEntry->uiFile);
		sLocation.iLine = psEntry->iLine;
		sLocation.iColumn = psEntry->iColumn;
		sLocation.iLength = psEntry->iLength;
		sLocation.uiRole = psEntry->uiRole;
		sLocation.uiFlags = psEntry->uiFlags;
		sLocation.uiUsage = psEntry->uiUsage;
		sLocation.iContainer = (psEntry->iContainer >= 0) ? aiSymbols.GetValue((size)psEntry->iContainer) : -1;
		AddLocation(iSymbol, &sLocation);
	}

	//The classes' bases and the virtual functions, for the overrides of a function (FindOverrides).
	for (i = 0; i + 2 < pcUnit->maiBaseLinks.NumElements(); i += 3)
	{
		iClass = aiSymbols.GetValue((size)pcUnit->maiBaseLinks.GetValue(i));
		iBase = aiSymbols.GetValue((size)pcUnit->maiBaseLinks.GetValue(i + 1));
		AddBaseLink(iClass, iBase, (uint32)aiFiles.GetValue((size)pcUnit->maiBaseLinks.GetValue(i + 2)));
	}
	for (i = 0; i + 1 < pcUnit->maiVirtuals.NumElements(); i += 2)
	{
		AddVirtual(aiSymbols.GetValue((size)pcUnit->maiVirtuals.GetValue(i)), (uint32)aiFiles.GetValue((size)pcUnit->maiVirtuals.GetValue(i + 1)));
	}

	//The //noinspection comments, each once (two units that include a header without a CCPPIndexedFiles both gather it).
	for (i = 0; i < pcUnit->masSuppressions.NumElements(); i++)
	{
		psUnitSuppression = pcUnit->masSuppressions.Get(i);
		if ((paiSkipped != NULL) && (paiSkipped->GetValue(psUnitSuppression->uiFile) != 0))
		{
			continue;
		}
		uiFile = (uint32)aiFiles.GetValue(psUnitSuppression->uiFile);
		for (j = 0; j < masSuppressions.NumElements(); j++)
		{
			psSuppression = masSuppressions.Get(j);
			if ((psSuppression->uiFile == uiFile) && (psSuppression->iFirstLine == psUnitSuppression->iFirstLine) && (psSuppression->iFirstColumn == psUnitSuppression->iFirstColumn) && psSuppression->szNames.Equals(psUnitSuppression->szNames.Text()))
			{
				break;
			}
		}
		if (j == masSuppressions.NumElements())
		{
			psSuppression = masSuppressions.Add();
			*psSuppression = *psUnitSuppression;
			psSuppression->uiFile = uiFile;
			psSuppression->szNames.Init(psUnitSuppression->szNames.Text());
		}
	}

	//The ThreadRole.h marks, each once, as the suppressions.
	for (i = 0; i < pcUnit->masThreadMarks.NumElements(); i++)
	{
		psUnitMark = pcUnit->masThreadMarks.Get(i);
		if ((paiSkipped != NULL) && (paiSkipped->GetValue(psUnitMark->uiFile) != 0))
		{
			continue;
		}
		uiFile = (uint32)aiFiles.GetValue(psUnitMark->uiFile);
		for (j = 0; j < masThreadMarks.NumElements(); j++)
		{
			psMark = masThreadMarks.Get(j);
			if ((psMark->uiFile == uiFile) && (psMark->iLine == psUnitMark->iLine) && (psMark->iColumn == psUnitMark->iColumn))
			{
				break;
			}
		}
		if (j == masThreadMarks.NumElements())
		{
			psMark = masThreadMarks.Add();
			*psMark = *psUnitMark;
			psMark->uiFile = uiFile;
			psMark->iSymbol = (psUnitMark->iSymbol >= 0) ? aiSymbols.GetValue((size)psUnitMark->iSymbol) : -1;
			psMark->szThread.Init(psUnitMark->szThread.Text());
		}
	}
	MergeFindings(pcUnit, &aiFiles, paiSkipped);
	mcBodies.Merge(&pcUnit->mcBodies, &aiFiles, paiSkipped);
	aiFiles.Kill();
	aiSymbols.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What pcUnit's checks found, each once (a header's is found in each unit
// that includes it), their files paiFiles' indexes; none in a file
// paiSkipped skips.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::MergeFindings(CCPPIndexUnit* pcUnit, CArrayInt* paiFiles, CArrayInt* paiSkipped)
{
	SCPPIndexFinding*	psFinding;
	SCPPIndexFinding*	psUnitFinding;
	uint32				uiFile;
	size				i;
	size				j;

	for (i = 0; i < pcUnit->masFindings.NumElements(); i++)
	{
		psUnitFinding = pcUnit->masFindings.Get(i);
		if ((paiSkipped != NULL) && (paiSkipped->GetValue(psUnitFinding->uiFile) != 0))
		{
			continue;
		}
		uiFile = (uint32)paiFiles->GetValue(psUnitFinding->uiFile);
		for (j = 0; j < masFindings.NumElements(); j++)
		{
			psFinding = masFindings.Get(j);
			if ((psFinding->uiFile == uiFile) && (psFinding->iLine == psUnitFinding->iLine) && (psFinding->iColumn == psUnitFinding->iColumn) && psFinding->szCheck.Equals(psUnitFinding->szCheck))
			{
				break;
			}
		}
		if (j == masFindings.NumElements())
		{
			psFinding = masFindings.Add();
			*psFinding = *psUnitFinding;
			psFinding->uiFile = uiFile;
			psFinding->szCheck.Init(psUnitFinding->szCheck.Text());
			psFinding->szMessage.Init(psUnitFinding->szMessage.Text());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index's symbol for each of the unit's keys a place, link, virtual
// or mark Merge keeps names (-1 for the others) in paiSymbols, made in
// the order a unit gathers them, whichever of its files are kept: the
// classes' bases and virtuals first (gathered in every file, before the
// names), in the keys' order, then each key as the first place kept
// names it (its container first), then the marks'.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddKeptSymbols(CCPPIndexUnit* pcUnit, CArrayInt* paiSkipped, CArrayInt* paiSymbols)
{
	size					i;
	SCPPIndexEntry*			psEntry;
	SCPPIndexThreadMark*	psMark;

	for (i = 0; i < pcUnit->mcKeys.NumElements(); i++)
	{
		paiSymbols->Add(-1);
	}
	for (i = 0; i + 2 < pcUnit->maiBaseLinks.NumElements(); i += 3)
	{
		paiSymbols->SetValue((size)pcUnit->maiBaseLinks.GetValue(i), 0);
		paiSymbols->SetValue((size)pcUnit->maiBaseLinks.GetValue(i + 1), 0);
	}
	for (i = 0; i + 1 < pcUnit->maiVirtuals.NumElements(); i += 2)
	{
		paiSymbols->SetValue((size)pcUnit->maiVirtuals.GetValue(i), 0);
	}
	for (i = 0; i < pcUnit->mcKeys.NumElements(); i++)
	{
		if (paiSymbols->GetValue(i) == 0)
		{
			paiSymbols->SetValue(i, GetSymbolIndex(pcUnit->mcKeys.GetKey(i), (ECPPSymbolKind)pcUnit->maiKinds.GetValue(i)));
		}
	}
	for (i = 0; i < pcUnit->masEntries.NumElements(); i++)
	{
		psEntry = pcUnit->masEntries.Get(i);
		if ((paiSkipped->GetValue(psEntry->uiFile) == 0) || psEntry->bKeptIndexed)
		{
			if (psEntry->iContainer >= 0)
			{
				AddKeptSymbol(pcUnit, paiSymbols, (size)psEntry->iContainer);
			}
			AddKeptSymbol(pcUnit, paiSymbols, psEntry->uiKey);
		}
	}
	for (i = 0; i < pcUnit->masThreadMarks.NumElements(); i++)
	{
		psMark = pcUnit->masThreadMarks.Get(i);
		if ((paiSkipped->GetValue(psMark->uiFile) == 0) && (psMark->iSymbol >= 0))
		{
			AddKeptSymbol(pcUnit, paiSymbols, (size)psMark->iSymbol);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index's symbol for the unit's key uiKey in paiSymbols, made if it
// hasn't one yet (AddKeptSymbols).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddKeptSymbol(CCPPIndexUnit* pcUnit, CArrayInt* paiSymbols, size uiKey)
{
	if (paiSymbols->GetValue(uiKey) < 0)
	{
		paiSymbols->SetValue(uiKey, GetSymbolIndex(pcUnit->mcKeys.GetKey(uiKey), (ECPPSymbolKind)pcUnit->maiKinds.GetValue(uiKey)));
	}
}


//The index's walks go on to each child: names (FindNames), containers (FindContainers) and classes' bases and
//virtual functions (FindHierarchy).
class CCPPIndexNameChildren : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*		mpcTokeniser;
	CArrayIndexTokens*	mpasTokens;
	bool				mbInDefinition;
	bool				mbCLinkage;

	void	Visit(CCPPSyntax* pcChild) override	{ CCPPIndex::FindNames(mpcTokeniser, pcChild, mpasTokens, mbInDefinition, mbCLinkage); }
};


class CCPPIndexContainerChildren : public CCPPSyntaxChildVisitor
{
public:
	CArrayIndexTokens*	mpasTokens;

	void	Visit(CCPPSyntax* pcChild) override	{ CCPPIndex::FindContainers(pcChild, mpasTokens); }
};


class CCPPIndexHierarchyChildren : public CCPPSyntaxChildVisitor
{
public:
	CCPPTokeniser*	mpcTokeniser;
	CCPPSymbolKey*	mpcKeys;
	CCPPSyntaxTree*	mpcTree;
	CCPPIndexUnit*	mpcDest;

	void	Visit(CCPPSyntax* pcChild) override	{ CCPPIndex::FindHierarchy(mpcTokeniser, mpcKeys, mpcTree, pcChild, mpcDest); }
};


//////////////////////////////////////////////////////////////////////////
//
// Each token's innermost class or function definition: its node is set
// on every token it spans, then its children's on theirs.  The tokens of
// a template's declaration are said to be in one.
// A parameter's name is in the function only if it is one of its own: x in
// void (*pf)(int x) names nothing the function has.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::FindContainers(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens)
{
	int32			iToken;
	SCPPIndexToken*	psToken;
	CCPPSyntaxName*	pcName;
	CCPPIndexContainerChildren	cChildren;

	if (pcNode->GetKind() == CPPS_TemplateDeclaration)
	{
		for (iToken = pcNode->miFirstToken; (iToken >= 0) && (iToken <= pcNode->miLastToken); iToken++)
		{
			psToken = pasTokens->SafeGet((size)iToken);
			if (psToken)
			{
				psToken->bTemplate = true;
			}
		}
	}
	if ((pcNode->GetKind() == CPPS_FunctionDefinition) || ((pcNode->GetKind() == CPPS_ClassSpecifier) && ((CCPPSyntaxClassSpecifier*)pcNode)->mpcName))
	{
		for (iToken = pcNode->miFirstToken; (iToken >= 0) && (iToken <= pcNode->miLastToken); iToken++)
		{
			psToken = pasTokens->SafeGet((size)iToken);
			if (psToken)
			{
				psToken->pcContainer = pcNode;
			}
		}
	}
	if ((pcNode->GetKind() == CPPS_Parameter) && ((CCPPSyntaxParameter*)pcNode)->mpcDeclarator)
	{
		pcName = ((CCPPSyntaxParameter*)pcNode)->mpcDeclarator->GetName();
		psToken = (pcName && pcName->GetLast()) ? pasTokens->SafeGet((size)pcName->GetLast()->miName) : NULL;
		if (psToken && psToken->pcContainer && IsOfFunctionType((CCPPSyntaxParameter*)pcNode, psToken->pcContainer))
		{
			psToken->pcContainer = NULL;
		}
	}
	cChildren.mpasTokens = pasTokens;
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter in a function's definition isn't the function's own
// but one of a function's type or declaration written in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsOfFunctionType(CCPPSyntaxParameter* pcParameter, CCPPSyntax* pcContainer)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntax*				pcSuffix;

	pcSuffix = pcParameter->mpcParent;
	if ((pcContainer->GetKind() != CPPS_FunctionDefinition) || !pcSuffix || !pcSuffix->mpcParent || (pcSuffix->mpcParent->GetKind() != CPPS_Declarator))
	{
		return false;
	}
	pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcContainer)->mpcDeclarator;
	return pcDeclarator && (pcDeclarator->GetFunctionSuffix() != pcSuffix);
}


class CCPPIndexUsageChildren : public CCPPSyntaxChildVisitor
{
public:
	CArrayIndexTokens*	mpasTokens;
	SCPPUsageContext*	mpsContext;

	void	Visit(CCPPSyntax* pcChild) override	{ CCPPIndex::FindUsageTypes(pcChild, mpasTokens, mpsContext); }
};


//////////////////////////////////////////////////////////////////////////
//
// Each token's usage type, from the nodes it is in: a node says what the
// names it spans are used as (a parameter's, as its type), then its
// children say it again for theirs, the innermost last.  After the
// children, the names a node uses itself are set: what a call calls,
// what an assignment assigns to.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::FindUsageTypes(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, SCPPUsageContext* psContext)
{
	CCPPIndexUsageChildren	cChildren;
	SCPPUsageContext		sContext;
	ECPPSyntax				eKind;
	ECppTokens				eOperator;
	CCPPSyntaxName*			pcName;
	SCPPIndexToken*			psToken;

	sContext = *psContext;
	cChildren.mpasTokens = pasTokens;
	cChildren.mpsContext = &sContext;
	if (psContext->bTemplateArgument)
	{
		//All of a template argument is one, whatever it is made of.
		FillUsageType(pcNode, pasTokens, CPPUT_TemplateArgument);
		return;
	}

	eKind = pcNode->GetKind();
	switch (eKind)
	{
	case CPPS_TranslationUnit:
	case CPPS_Namespace:
	case CPPS_LinkageSpecification:
		sContext.eScope = CPPUS_Namespace;
		sContext.bExpression = false;
		break;
	case CPPS_ClassSpecifier:
		sContext.eScope = CPPUS_Class;
		sContext.bExpression = false;
		break;
	case CPPS_FunctionDefinition:
		FillUsageType(pcNode, pasTokens, CPPUT_Function);
		sContext.eScope = CPPUS_Function;
		sContext.bExpression = false;
		break;
	case CPPS_SimpleDeclaration:
		FillUsageType(pcNode, pasTokens, GetDeclarationUsageType(pcNode, psContext->eScope));
		sContext.bExpression = false;
		break;
	case CPPS_RangeForStatement:
		FillUsageType(pcNode, pasTokens, CPPUT_Local);
		break;
	case CPPS_Parameter:
		FillUsageType(pcNode, pasTokens, CPPUT_Parameter);
		sContext.bExpression = false;
		break;
	case CPPS_BaseSpecifier:
		FillUsageType(pcNode, pasTokens, CPPUT_BaseClass);
		break;
	case CPPS_AliasDeclaration:
	case CPPS_UsingDeclaration:
	case CPPS_UsingDirective:
		FillUsageType(pcNode, pasTokens, CPPUT_Alias);
		break;
	case CPPS_TypeId:
		if (psContext->bExpression)
		{
			FillUsageType(pcNode, pasTokens, CPPUT_TypeInExpression);
		}
		break;
	case CPPS_NameComponent:
		//What a name component has in it is its template's arguments.
		sContext.bTemplateArgument = true;
		break;
	case CPPS_TypeParameter:
		//A type parameter's default (template<class M = CFoo>) is a template argument: the one used when none is given.
		if (((CCPPSyntaxTypeParameter*)pcNode)->mpcDefault)
		{
			FillUsageType((CCPPSyntax*)((CCPPSyntaxTypeParameter*)pcNode)->mpcDefault, pasTokens, CPPUT_TemplateArgument);
		}
		break;
	default:
		if ((eKind >= CPPS_LiteralExpression) && (eKind <= CPPS_NoexceptExpression) && !psContext->bExpression)
		{
			//An expression's names are read, but for what says otherwise inside it.
			FillUsageType(pcNode, pasTokens, CPPUT_Read);
			sContext.bExpression = true;
		}
		break;
	}

	pcNode->VisitFields(&cChildren);

	switch (eKind)
	{
	case CPPS_CallExpression:
		SetNameUsageType(((CCPPSyntaxCallExpression*)pcNode)->mpcCallee, pasTokens, CPPUT_Call);
		break;
	case CPPS_BinaryExpression:
		eOperator = ((CCPPSyntaxBinaryExpression*)pcNode)->meOperator;
		if (IsCPPAssignment(eOperator))
		{
			psToken = SetNameUsageType(((CCPPSyntaxBinaryExpression*)pcNode)->mpcLeft, pasTokens, CPPUT_Write);
			if (psToken && IsValueUsed(pcNode))
			{
				psToken->bWriteRead = true;
			}
		}
		break;
	case CPPS_UnaryExpression:
		eOperator = ((CCPPSyntaxUnaryExpression*)pcNode)->meOperator;
		if ((eOperator == CT_Increment) || (eOperator == CT_Decrement))
		{
			psToken = SetNameUsageType(((CCPPSyntaxUnaryExpression*)pcNode)->mpcOperand, pasTokens, CPPUT_Write);
			if (psToken && IsValueUsed(pcNode))
			{
				psToken->bWriteRead = true;
			}
		}
		break;
	case CPPS_MemberInitializer:
		pcName = ((CCPPSyntaxMemberInitializer*)pcNode)->mpcName;
		if (pcName && pcName->GetLast() && (pcName->GetLast()->miName >= 0) && pasTokens->SafeGet((size)pcName->GetLast()->miName))
		{
			pasTokens->Get((size)pcName->GetLast()->miName)->uiUsage = CPPUT_Write;
		}
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every token pcNode spans is used as eUsage, until something inside it
// says otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::FillUsageType(CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, ECPPUsageType eUsage)
{
	int32			iToken;
	SCPPIndexToken*	psToken;

	for (iToken = pcNode->miFirstToken; (iToken >= 0) && (iToken <= pcNode->miLastToken); iToken++)
	{
		psToken = pasTokens->SafeGet((size)iToken);
		if (psToken)
		{
			psToken->uiUsage = (uint8)eUsage;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name an expression is (x, (x), o.x or p->x) is used as eUsage; any
// other expression names nothing.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexToken* CCPPIndex::SetNameUsageType(CCPPSyntax* pcExpression, CArrayIndexTokens* pasTokens, ECPPUsageType eUsage)
{
	CCPPSyntaxName*	pcName;
	SCPPIndexToken*	psToken;

	while (pcExpression && (pcExpression->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcExpression = ((CCPPSyntaxParenthesisedExpression*)pcExpression)->mpcExpression;
	}
	if (pcExpression == NULL)
	{
		return NULL;
	}
	if (pcExpression->GetKind() == CPPS_IdExpression)
	{
		pcName = ((CCPPSyntaxIdExpression*)pcExpression)->mpcName;
	}
	else if (pcExpression->GetKind() == CPPS_MemberExpression)
	{
		pcName = ((CCPPSyntaxMemberExpression*)pcExpression)->mpcName;
	}
	else
	{
		return NULL;
	}
	if (pcName && pcName->GetLast() && (pcName->GetLast()->miName >= 0))
	{
		psToken = pasTokens->SafeGet((size)pcName->GetLast()->miName);
		if (psToken)
		{
			psToken->uiUsage = (uint8)eUsage;
		}
		return psToken;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what pcExpression (an assignment, an increment or a decrement)
// yields is used: it isn't a statement of its own, a for's increment or
// a comma's left side (or its right, when the comma's isn't used).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsValueUsed(CCPPSyntax* pcExpression)
{
	CCPPSyntax*	pcParent;

	pcParent = pcExpression->mpcParent;
	while (pcParent && (pcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcExpression = pcParent;
		pcParent = pcParent->mpcParent;
	}
	if ((pcParent == NULL) || (pcParent->GetKind() == CPPS_ExpressionStatement))
	{
		return false;
	}
	if (pcParent->GetKind() == CPPS_ForStatement)
	{
		return (CCPPSyntax*)((CCPPSyntaxForStatement*)pcParent)->mpcIncrement != pcExpression;
	}
	if ((pcParent->GetKind() == CPPS_BinaryExpression) && (((CCPPSyntaxBinaryExpression*)pcParent)->meOperator == CT_Comma))
	{
		return (((CCPPSyntaxBinaryExpression*)pcParent)->mpcLeft != pcExpression) && IsValueUsed(pcParent);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a simple declaration's names are used as, where it is: a typedef's
// are an alias's, a function declaration's are its, and a variable's are
// a field's, a local's or a global's.  A declaration that declares
// nothing (class C { ... };) leaves its names to what is in it.
//
//////////////////////////////////////////////////////////////////////////
ECPPUsageType CCPPIndex::GetDeclarationUsageType(CCPPSyntax* pcNode, ECPPUsageScope eScope)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntax*						pcDeclarator;
	CCPPSyntaxInitDeclarator*		pcInit;
	size							i;

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcNode;
	if (pcSimple->mpcSpecifiers && (pcSimple->mpcSpecifiers->muiFlags & CPPDS_TYPEDEF))
	{
		return CPPUT_Alias;
	}
	if (pcSimple->macpDeclarators.NumElements() == 0)
	{
		return CPPUT_Other;
	}
	for (i = 0; i < pcSimple->macpDeclarators.NumElements(); i++)
	{
		pcDeclarator = pcSimple->macpDeclarators.GetPtr(i);
		if (pcDeclarator && (pcDeclarator->GetKind() == CPPS_InitDeclarator))
		{
			pcInit = (CCPPSyntaxInitDeclarator*)pcDeclarator;
			if (pcInit->mpcDeclarator && pcInit->mpcDeclarator->IsFunction())
			{
				return CPPUT_Function;
			}
		}
	}
	switch (eScope)
	{
	case CPPUS_Class:
		return CPPUT_Field;
	case CPPUS_Function:
		return CPPUT_Local;
	default:
		return CPPUT_Global;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A type named in an expression (CFoo(1), (CFoo*)p) constructs or casts
// to it: it isn't read, written or called.  A label's goto is none of the
// kinds.
//
//////////////////////////////////////////////////////////////////////////
ECPPUsageType CCPPIndex::GetSymbolUsageType(CCPPSymbol* pcSymbol, ECPPUsageType eUsage)
{
	ECPPSymbolKind	eKind;

	if (pcSymbol && (pcSymbol->meKind == CPPSK_Label))
	{
		//A goto: no kind of use the others are (not its function's declaration, which it is in).
		return CPPUT_Other;
	}
	if ((pcSymbol == NULL) || ((eUsage != CPPUT_Read) && (eUsage != CPPUT_Write) && (eUsage != CPPUT_Call)))
	{
		return eUsage;
	}
	eKind = pcSymbol->meKind;
	if ((eKind == CPPSK_Class) || (eKind == CPPSK_Enum) || (eKind == CPPSK_Typedef) || (eKind == CPPSK_ClassTemplate) || (eKind == CPPSK_AliasTemplate) ||
		(eKind == CPPSK_TypeParameter) || (eKind == CPPSK_BuiltinType))
	{
		return CPPUT_TypeInExpression;
	}
	return eUsage;
}


//////////////////////////////////////////////////////////////////////////
//
// Every place a name is in szFileName is forgotten, before the file is
// indexed again after it has changed, and the base classes and virtual
// functions it declares.  Its symbols are kept, with their places in other
// files; one named only there is left with none.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::RemoveFile(const char* szFileName)
{
	int					iFile;
	size				i;
	bool				bHierarchy;
	size				j;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	iFile = FindCPPIndexText(&mcFiles, szFileName);
	if (iFile < 0)
	{
		return;
	}
	for (i = 0; i < mapcSymbols.NumElements(); i++)
	{
		pcSymbol = mapcSymbols.GetPtr(i);
		for (j = pcSymbol->masLocations.NumElements(); j > 0; j--)
		{
			psLocation = pcSymbol->masLocations.Get(j - 1);
			if (psLocation->uiFile == (uint32)iFile)
			{
				mcLocations.Remove(GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn));
				mcSharedPlaces.Remove(GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn));
				pcSymbol->masLocations.RemoveAt(j - 1, true);
			}
		}
	}

	//The file's base classes and virtual functions go; the classes' and functions' are made again from the rest.
	bHierarchy = false;
	for (i = masBaseLinks.NumElements(); i > 0; i--)
	{
		if (masBaseLinks.Get(i - 1)->uiFile == (uint32)iFile)
		{
			mcHierarchyKeys.Remove(GetHierarchyKey(masBaseLinks.Get(i - 1)->iClass, masBaseLinks.Get(i - 1)->iBase, (uint32)iFile));
			masBaseLinks.RemoveAt(i - 1, true);
			bHierarchy = true;
		}
	}
	for (i = masVirtuals.NumElements(); i > 0; i--)
	{
		if (masVirtuals.Get(i - 1)->uiFile == (uint32)iFile)
		{
			mcHierarchyKeys.Remove(GetHierarchyKey(masVirtuals.Get(i - 1)->iFunction, -1, (uint32)iFile));
			masVirtuals.RemoveAt(i - 1, true);
			bHierarchy = true;
		}
	}
	if (bHierarchy)
	{
		RemakeHierarchy();
	}
	for (i = masSuppressions.NumElements(); i > 0; i--)
	{
		if (masSuppressions.Get(i - 1)->uiFile == (uint32)iFile)
		{
			masSuppressions.Get(i - 1)->szNames.Kill();
			masSuppressions.RemoveAt(i - 1, true);
		}
	}
	for (i = masThreadMarks.NumElements(); i > 0; i--)
	{
		if (masThreadMarks.Get(i - 1)->uiFile == (uint32)iFile)
		{
			masThreadMarks.Get(i - 1)->szThread.Kill();
			masThreadMarks.RemoveAt(i - 1, true);
		}
	}
	for (i = masFindings.NumElements(); i > 0; i--)
	{
		if (masFindings.Get(i - 1)->uiFile == (uint32)iFile)
		{
			masFindings.Get(i - 1)->szMessage.Kill();
			masFindings.Get(i - 1)->szCheck.Kill();
			masFindings.RemoveAt(i - 1, true);
		}
	}
	mcBodies.RemoveFile((uint32)iFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The key a base class link (iFirst the class, iSecond the base) or a
// virtual (iFirst the function, iSecond -1) is kept by, in a file.
//
//////////////////////////////////////////////////////////////////////////
int64 CCPPIndex::GetHierarchyKey(int32 iFirst, int32 iSecond, uint32 uiFile)
{
	return ((int64)iFirst << 42) ^ ((int64)(iSecond + 1) << 21) ^ (int64)uiFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The class iClass has iBase as a base class, as file uiFile says.  Each
// is kept once, whichever units say so.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddBaseLink(int32 iClass, int32 iBase, uint32 uiFile)
{
	int64				lliKey;
	int32				iOne;
	SCPPIndexBaseLink*	psLink;
	CCPPIndexSymbol*	pcClass;

	lliKey = GetHierarchyKey(iClass, iBase, uiFile);
	if ((iClass == iBase) || mcHierarchyKeys.Get(lliKey))
	{
		return;
	}
	iOne = 1;
	mcHierarchyKeys.Put(lliKey, &iOne);
	psLink = masBaseLinks.Add();
	psLink->iClass = iClass;
	psLink->iBase = iBase;
	psLink->uiFile = uiFile;
	pcClass = mapcSymbols.GetPtr((size)iClass);
	if (pcClass->maiBases.Find(iBase) == ARRAY_ELEMENT_NOT_FOUND)
	{
		pcClass->maiBases.Add(iBase);
		mapcSymbols.GetPtr((size)iBase)->maiDerived.Add(iClass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The member function iFunction is declared virtual, override or final in
// file uiFile.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddVirtual(int32 iFunction, uint32 uiFile)
{
	int64				lliKey;
	int32				iOne;
	SCPPIndexVirtual*	psVirtual;

	lliKey = GetHierarchyKey(iFunction, -1, uiFile);
	if (mcHierarchyKeys.Get(lliKey))
	{
		return;
	}
	iOne = 1;
	mcHierarchyKeys.Put(lliKey, &iOne);
	psVirtual = masVirtuals.Add();
	psVirtual->iFunction = iFunction;
	psVirtual->uiFile = uiFile;
	mapcSymbols.GetPtr((size)iFunction)->mbVirtual = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols' base classes, derived classes and virtual flags made again
// from the links and virtuals the files say, after a file has gone.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::RemakeHierarchy(void)
{
	size				i;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexBaseLink*	psLink;

	for (i = 0; i < mapcSymbols.NumElements(); i++)
	{
		pcSymbol = mapcSymbols.GetPtr(i);
		pcSymbol->maiBases.ReInit();
		pcSymbol->maiDerived.ReInit();
		pcSymbol->mbVirtual = false;
	}
	for (i = 0; i < masBaseLinks.NumElements(); i++)
	{
		psLink = masBaseLinks.Get(i);
		pcSymbol = mapcSymbols.GetPtr((size)psLink->iClass);
		if (pcSymbol->maiBases.Find(psLink->iBase) == ARRAY_ELEMENT_NOT_FOUND)
		{
			pcSymbol->maiBases.Add(psLink->iBase);
			mapcSymbols.GetPtr((size)psLink->iBase)->maiDerived.Add(psLink->iClass);
		}
	}
	for (i = 0; i < masVirtuals.NumElements(); i++)
	{
		mapcSymbols.GetPtr((size)masVirtuals.Get(i)->iFunction)->mbVirtual = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The base classes of the classes pcNode defines, and the member
// functions it declares virtual, override or final.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::FindHierarchy(CCPPTokeniser* pcTokeniser, CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntax* pcNode, CCPPIndexUnit* pcDest)
{
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntax*					pcDeclarator;
	CCPPScope*					pcBase;
	CChars						szClass;
	CChars						szBase;
	ECPPSymbolKind				eKind;
	bool						bVirtual;
	size						i;
	CCPPIndexHierarchyChildren	cChildren;
	CSourceFile*				pcFile;

	switch (pcNode->GetKind())
	{
	case CPPS_ClassSpecifier:
		pcClass = (CCPPSyntaxClassSpecifier*)pcNode;
		pcFile = (pcClass->mpcName && pcClass->mpcName->GetLast()) ? GetTokenFile(pcTokeniser, pcClass->mpcName->GetLast()->miName) : NULL;
		if (pcFile && pcClass->mpcScope && (pcClass->mpcScope->mapcBases.NumElements() > 0))
		{
			szClass.Init();
			if (GetContainerKey(pcKeys, pcTree, pcNode, &szClass, &eKind))
			{
				szBase.Init();
				for (i = 0; i < pcClass->mpcScope->mapcBases.NumElements(); i++)
				{
					pcBase = pcClass->mpcScope->mapcBases.GetPtr(i);
					szBase.Clear();
					if (pcBase && pcBase->mpcOwner && pcKeys->GetKey(pcBase->mpcOwner, &szBase))
					{
						pcDest->AddBase(szClass.Text(), eKind, szBase.Text(), pcBase->mpcOwner->meKind, pcFile);
					}
				}
				szBase.Kill();
			}
			szClass.Kill();
		}
		break;
	case CPPS_SimpleDeclaration:
		pcSimple = (CCPPSyntaxSimpleDeclaration*)pcNode;
		bVirtual = pcSimple->mpcSpecifiers && (pcSimple->mpcSpecifiers->muiFlags & CPPDS_VIRTUAL);
		for (i = 0; i < pcSimple->macpDeclarators.NumElements(); i++)
		{
			pcDeclarator = pcSimple->macpDeclarators.GetPtr(i);
			if (pcDeclarator && (pcDeclarator->GetKind() == CPPS_InitDeclarator))
			{
				pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcDeclarator)->mpcDeclarator;
			}
			if (pcDeclarator && (pcDeclarator->GetKind() == CPPS_Declarator))
			{
				GatherVirtual(pcTokeniser, pcKeys, pcTree, (CCPPSyntaxDeclarator*)pcDeclarator, bVirtual, pcDest);
			}
		}
		break;
	case CPPS_FunctionDefinition:
		pcDefinition = (CCPPSyntaxFunctionDefinition*)pcNode;
		bVirtual = pcDefinition->mpcSpecifiers && (pcDefinition->mpcSpecifiers->muiFlags & CPPDS_VIRTUAL);
		GatherVirtual(pcTokeniser, pcKeys, pcTree, pcDefinition->mpcDeclarator, bVirtual, pcDest);
		break;
	default:
		break;
	}

	cChildren.mpcTokeniser = pcTokeniser;
	cChildren.mpcKeys = pcKeys;
	cChildren.mpcTree = pcTree;
	cChildren.mpcDest = pcDest;
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// The function pcDeclarator declares is virtual if bVirtual (it has the
// virtual specifier).  Declared override or final it isn't for that: they
// say it overrides a virtual function, and if none is virtual it overrides
// nothing (an error, [class.virtual] 5), so FindOverrides finds its family
// virtual only if one of them is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherVirtual(CCPPTokeniser* pcTokeniser, CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntaxDeclarator* pcDeclarator, bool bVirtual, CCPPIndexUnit* pcDest)
{
	CCPPSyntaxName*				pcName;
	SCPPTokenSymbol*			psSymbol;
	CChars						szKey;
	CSourceFile*				pcFile;

	if ((pcDeclarator == NULL) || !pcDeclarator->IsFunction() || !bVirtual)
	{
		return;
	}
	pcName = pcDeclarator->GetName();
	if ((pcName == NULL) || (pcName->GetLast() == NULL) || (pcName->GetLast()->miName < 0))
	{
		return;
	}
	psSymbol = pcTree->GetTokenSymbol(pcName->GetLast()->miName);
	pcFile = GetTokenFile(pcTokeniser, pcName->GetLast()->miName);
	if ((psSymbol == NULL) || (psSymbol->pcSymbol == NULL) || !pcKeys->IsFunction(psSymbol->pcSymbol) || (pcFile == NULL))
	{
		return;
	}
	szKey.Init();
	if (pcKeys->GetFunctionKey(psSymbol->pcSymbol, pcDeclarator, &szKey))
	{
		pcDest->AddVirtual(szKey.Text(), psSymbol->pcSymbol->meKind, pcFile);
	}
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file iToken was written in, where its macro was used if a macro
// made it; NULL if it isn't known.
//
//////////////////////////////////////////////////////////////////////////
CSourceFile* CCPPIndex::GetTokenFile(CCPPTokeniser* pcTokeniser, int32 iToken)
{
	SPreprocessedToken*	psSource;
	SPreprocessedToken	sMacroUse;

	if ((iToken < 0) || ((size)iToken >= pcTokeniser->NumTokens()))
	{
		return NULL;
	}
	psSource = pcTokeniser->GetSource(pcTokeniser->Get((size)iToken));
	if (psSource->iExpansion != -1)
	{
		return GetMacroUse(pcTokeniser, psSource, &sMacroUse) ? sMacroUse.pcFile : NULL;
	}
	return psSource->pcFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The key and kind of the class or function pcContainer defines.  False
// if its name isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::GetContainerKey(CCPPSymbolKey* pcKeys, CCPPSyntaxTree* pcTree, CCPPSyntax* pcContainer, CChars* pszDest, ECPPSymbolKind* peKind)
{
	CCPPSyntaxName*			pcName;
	CCPPSyntaxDeclarator*	pcDeclarator;
	SCPPTokenSymbol*		psSymbol;

	pcDeclarator = NULL;
	if (pcContainer->GetKind() == CPPS_FunctionDefinition)
	{
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcContainer)->mpcDeclarator;
		pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
	}
	else
	{
		pcName = ((CCPPSyntaxClassSpecifier*)pcContainer)->mpcName;
	}
	if ((pcName == NULL) || (pcName->GetLast() == NULL) || (pcName->GetLast()->miName < 0))
	{
		return false;
	}
	psSymbol = pcTree->GetTokenSymbol(pcName->GetLast()->miName);
	if ((psSymbol == NULL) || (psSymbol->pcSymbol == NULL))
	{
		return false;
	}
	*peKind = psSymbol->pcSymbol->meKind;
	if (pcDeclarator && pcKeys->IsFunction(psSymbol->pcSymbol))
	{
		return pcKeys->GetFunctionKey(psSymbol->pcSymbol, pcDeclarator, pszDest);
	}
	return pcKeys->GetKey(psSymbol->pcSymbol, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// If pcLinkage is extern "C" (any language but C++): what it declares is
// labelled by its name alone.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsCLinkage(CCPPTokeniser* pcTokeniser, CCPPSyntaxLinkageSpecification* pcLinkage)
{
	CChars		szLanguage;
	CCPPToken*	pcToken;
	bool		bC;

	szLanguage.Init();
	pcToken = pcTokeniser->Get(pcLinkage->miLanguage);
	if (pcToken)
	{
		pcToken->Append(&szLanguage, pcTokeniser);
	}
	bC = !szLanguage.Contains("C++");
	szLanguage.Kill();
	return bC;
}


//////////////////////////////////////////////////////////////////////////
//
// If pcNode, a function's definition or declarator, declares a private
// member of the class it is in.  A friend declared there isn't a member.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPrivateMember(CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxClassSpecifier*	pcClass;

	if (CCPPAccess::DeclaredAccess(pcNode, &pcClass) != CPPA_Private)
	{
		return false;
	}
	pcSpecifiers = CCPPSyntaxDeclSpecifiers::Of((pcNode->GetKind() == CPPS_Declarator) ? pcNode->mpcParent : pcNode);
	return !pcSpecifiers || !(pcSpecifiers->muiFlags & CPPDS_FRIEND);
}


//////////////////////////////////////////////////////////////////////////
//
// The variable pcName's last part names is declared inside extern "C"
// (bCLinkage), or is a class's private field (bPrivate).
//
//////////////////////////////////////////////////////////////////////////
static void MarkVariable(CCPPSyntaxName* pcName, CArrayIndexTokens* pasTokens, bool bCLinkage, bool bPrivate)
{
	SCPPIndexToken*	psToken;

	if (pcName && pcName->GetLast() && (pcName->GetLast()->miName >= 0))
	{
		psToken = pasTokens->SafeGet((size)pcName->GetLast()->miName);
		if (psToken)
		{
			psToken->bCLinkage = psToken->bCLinkage || bCLinkage;
			psToken->bPrivate = psToken->bPrivate || bPrivate;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If pcNode, a function's definition or declarator, gives it internal
// linkage: a free function declared static, or one in an unnamed
// namespace.  A class's members aren't.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInternalLinkage(CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntax*					pcOuter;

	for (pcOuter = pcNode->mpcParent; pcOuter; pcOuter = pcOuter->mpcParent)
	{
		if (pcOuter->GetKind() == CPPS_ClassSpecifier)
		{
			return false;
		}
		if ((pcOuter->GetKind() == CPPS_Namespace) && (((CCPPSyntaxNamespace*)pcOuter)->miName < 0))
		{
			return true;
		}
	}
	pcSpecifiers = CCPPSyntaxDeclSpecifiers::Of((pcNode->GetKind() == CPPS_Declarator) ? pcNode->mpcParent : pcNode);
	return pcSpecifiers && (pcSpecifiers->muiFlags & CPPDS_STATIC);
}


//////////////////////////////////////////////////////////////////////////
//
// What the tree says about name tokens: the function declarators they
// name, the number of arguments a call passes the callee they name and
// whether they name what a definition defines.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::FindNames(CCPPTokeniser* pcTokeniser, CCPPSyntax* pcNode, CArrayIndexTokens* pasTokens, bool bInDefinition, bool bCLinkage)
{
	CCPPSyntaxName*			pcName;
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntaxExpression*	pcCallee;
	SCPPIndexToken*			psToken;
	CCPPIndexNameChildren	cChildren;
	int						iArguments;

	pcName = NULL;
	iArguments = 0;
	switch (pcNode->GetKind())
	{
	case CPPS_FunctionDefinition:
		pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcNode)->mpcDeclarator;
		pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
		bInDefinition = true;
		break;
	case CPPS_Declarator:
		pcDeclarator = (CCPPSyntaxDeclarator*)pcNode;
		if (pcDeclarator->IsFunction())
		{
			pcName = pcDeclarator->GetName();
		}
		else
		{
			//A variable declared inside extern "C", or a private field.
			MarkVariable(pcDeclarator->GetName(), pasTokens, bCLinkage, IsPrivateMember(pcDeclarator));
		}
		break;
	case CPPS_LinkageSpecification:
		bCLinkage = IsCLinkage(pcTokeniser, (CCPPSyntaxLinkageSpecification*)pcNode);
		break;
	case CPPS_ClassSpecifier:
		pcName = ((CCPPSyntaxClassSpecifier*)pcNode)->mpcName;
		bInDefinition = true;
		break;
	case CPPS_EnumSpecifier:
		pcName = ((CCPPSyntaxEnumSpecifier*)pcNode)->mpcName;
		bInDefinition = ((CCPPSyntaxEnumSpecifier*)pcNode)->mbBody;
		break;
	case CPPS_CallExpression:
		pcCallee = ((CCPPSyntaxCallExpression*)pcNode)->mpcCallee;
		if (pcCallee && (pcCallee->GetKind() == CPPS_IdExpression))
		{
			pcName = ((CCPPSyntaxIdExpression*)pcCallee)->mpcName;
		}
		else if (pcCallee && (pcCallee->GetKind() == CPPS_MemberExpression))
		{
			pcName = ((CCPPSyntaxMemberExpression*)pcCallee)->mpcName;
		}
		iArguments = (int)((CCPPSyntaxCallExpression*)pcNode)->macpArguments.NumElements() + 1;
		break;
	default:
		break;
	}

	if (pcName && pcName->GetLast() && (pcName->GetLast()->miName >= 0))
	{
		psToken = pasTokens->SafeGet((size)pcName->GetLast()->miName);
		if (psToken)
		{
			if (iArguments > 0)
			{
				psToken->iArguments = iArguments;
			}
			else
			{
				if ((pcNode->GetKind() == CPPS_FunctionDefinition) || (pcNode->GetKind() == CPPS_Declarator))
				{
					if (psToken->pcDeclarator == NULL)
					{
						psToken->pcDeclarator = (CCPPSyntaxDeclarator*)((pcNode->GetKind() == CPPS_Declarator) ? pcNode : ((CCPPSyntaxFunctionDefinition*)pcNode)->mpcDeclarator);
					}
					psToken->bInternal = psToken->bInternal || IsInternalLinkage(pcNode);
					psToken->bPrivate = psToken->bPrivate || IsPrivateMember(pcNode);
				}
				psToken->bDefinition = psToken->bDefinition || bInDefinition;
				psToken->bCLinkage = psToken->bCLinkage || (bCLinkage && (iArguments == 0) && (pcNode->GetKind() != CPPS_ClassSpecifier) && (pcNode->GetKind() != CPPS_EnumSpecifier));
			}
		}
	}

	//A definition's own name is defined; what is inside it is only declared or used.
	if (pcNode->GetKind() == CPPS_FunctionDefinition)
	{
		bInDefinition = false;
	}
	cChildren.mpcTokeniser = pcTokeniser;
	cChildren.mpasTokens = pasTokens;
	cChildren.mbInDefinition = (pcNode->GetKind() == CPPS_ClassSpecifier) || (pcNode->GetKind() == CPPS_EnumSpecifier) ? false : bInDefinition;
	//A class's members, a function's parameters and what its body declares aren't the linkage's.
	cChildren.mbCLinkage = bCLinkage && (pcNode->GetKind() != CPPS_ClassSpecifier) && (pcNode->GetKind() != CPPS_FunctionDefinition) &&
						   (pcNode->GetKind() != CPPS_Parameter) && !((pcNode->GetKind() == CPPS_Declarator) && ((CCPPSyntaxDeclarator*)pcNode)->IsFunction());
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the macro that made psSource was used in the source text, the
// outermost if one macro's body used another: ARRAY_BLOCK for the
// CArrayBlock it made (as BaseLib's arrays were).  psDest is a token there, as
// long as the macro's name.  False if it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::GetMacroUse(CCPPTokeniser* pcTokeniser, SPreprocessedToken* psSource, SPreprocessedToken* psDest)
{
	CPreprocessedTokens*	pcSource;
	SMacroExpansion*		psExpansion;

	pcSource = pcTokeniser->mpcSource;
	if ((pcSource == NULL) || (psSource->iExpansion < 0) || ((size)psSource->iExpansion >= pcSource->NumExpansions()))
	{
		return false;
	}
	psExpansion = pcSource->GetExpansion((size)psSource->iExpansion);
	while ((psExpansion->iParent >= 0) && ((size)psExpansion->iParent < pcSource->NumExpansions()))
	{
		psExpansion = pcSource->GetExpansion((size)psExpansion->iParent);
	}
	if (psExpansion->pcFile == NULL)
	{
		return false;
	}
	memcpy(psDest, psSource, sizeof(SPreprocessedToken));
	psDest->szText = psExpansion->szName;
	psDest->uiLength = psExpansion->uiNameLength;
	psDest->pcFile = psExpansion->pcFile;
	psDest->iLine = psExpansion->iLine;
	psDest->iColumn = psExpansion->iColumn;
	psDest->iExpansion = -1;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One name token: its symbol's key and where it is.  A function's
// declaration is keyed by the overload its declarator declares; a call
// by the overloads its number of arguments fits.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherToken(CCPPSymbolKey* pcKeys, SCPPTokenSymbol* psSymbol, SCPPIndexToken* psToken, SPreprocessedToken* psSource, uint16 uiFlags, CCPPIndexUnit* pcDest)
{
	CCPPSymbol*		pcSymbol;
	ECPPIndexRole	eRole;
	int				iKey;

	pcSymbol = psSymbol->pcSymbol;
	if ((psSymbol->uiRole == CPPTR_Reference) && pcKeys->IsFunction(pcSymbol))
	{
		GatherReferenceToOverload(pcKeys, pcSymbol, psToken->iArguments - 1, psSource, (ECPPUsageType)psToken->uiUsage, pcDest);
		return;
	}

	iKey = GetUnitKey(pcKeys, pcSymbol, (psSymbol->uiRole == CPPTR_Declaration) ? psToken->pcDeclarator : NULL, pcDest);
	if (iKey >= 0)
	{
		if (psSymbol->uiRole == CPPTR_Reference)
		{
			eRole = CPPIR_Reference;
		}
		else
		{
			eRole = psToken->bDefinition ? CPPIR_Definition : CPPIR_Declaration;
		}
		if ((eRole != CPPIR_Reference) && ((pcSymbol->meKind == CPPSK_Typedef) || (pcSymbol->meKind == CPPSK_AliasTemplate)))
		{
			uiFlags |= CPPIF_TYPEDEF;
		}
		pcDest->AddEntry(iKey, psSource, eRole, uiFlags, GetSymbolUsageType(pcSymbol, (ECPPUsageType)psToken->uiUsage));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's key (AddKey) of pcSymbol, or of the function pcDeclarator
// declares if it isn't NULL, worked out once per unit: a name is mostly
// named many times.  -1 if it has no key.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndex::GetUnitKey(CCPPSymbolKey* pcKeys, CCPPSymbol* pcSymbol, CCPPSyntaxDeclarator* pcDeclarator, CCPPIndexUnit* pcDest)
{
	int64	lliAddress;
	int32*	piCached;
	int32	iKey;
	CChars	szKey;
	bool	bKey;

	if (pcDeclarator && !pcKeys->IsFunction(pcSymbol))
	{
		pcDeclarator = NULL;
	}
	lliAddress = pcDeclarator ? (int64)(size)pcDeclarator : (int64)(size)pcSymbol;
	piCached = pcDest->mcCachedKeys.Get(lliAddress);
	if (piCached)
	{
		return *piCached;
	}

	szKey.Init();
	if (pcDeclarator)
	{
		bKey = pcKeys->GetFunctionKey(pcSymbol, pcDeclarator, &szKey);
	}
	else
	{
		bKey = pcKeys->GetKey(pcSymbol, &szKey);
	}
	iKey = bKey ? pcDest->AddKey(szKey.Text(), pcSymbol->meKind) : -1;
	szKey.Kill();
	pcDest->mcCachedKeys.Put(lliAddress, &iKey);
	return iKey;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name in a template's body is one the template's definition
// found (the binder resolved it: it doesn't depend on the template's
// parameters), and every instance the semantic pass typed resolved it to
// the same thing, of the name's own overloads.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsResolvedAsBound(SCPPTokenSymbol* psSymbol, SCPPResolvedName* psResolved, CCPPSemanticPass* pcPass)
{
	SCPPResolvedName*	psOther;
	CCPPSymbol*			pcOverload;

	if ((psSymbol == NULL) || (psSymbol->pcSymbol == NULL) || (psSymbol->uiRole != CPPTR_Reference))
	{
		return false;
	}
	for (pcOverload = psSymbol->pcSymbol; pcOverload && (pcOverload != psResolved->pcSymbol); pcOverload = pcOverload->mpcNext)
	{
	}
	if (pcOverload == NULL)
	{
		return false;
	}
	for (psOther = pcPass->GetNextResolved(psResolved); psOther; psOther = pcPass->GetNextResolved(psOther))
	{
		if ((psOther->pcSymbol != psResolved->pcSymbol) || (psOther->pcDeclarator != psResolved->pcDeclarator))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A name the semantic pass resolved: a reference to the member it names,
// or to the one overload a call calls.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherResolved(CCPPSymbolKey* pcKeys, SCPPResolvedName* psResolved, SPreprocessedToken* psSource, uint16 uiFlags, ECPPUsageType eUsage, CCPPIndexUnit* pcDest)
{
	int	iKey;

	iKey = GetUnitKey(pcKeys, psResolved->pcSymbol, psResolved->pcDeclarator, pcDest);
	if (iKey >= 0)
	{
		pcDest->AddEntry(iKey, psSource, CPPIR_Reference, uiFlags, GetSymbolUsageType(psResolved->pcSymbol, eUsage));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A use of a function name.  The parser finds a name's first overload,
// so the overloads declared with it that iArguments arguments fit (any,
// if iArguments is -1) are what it could call.  It is a reference to
// each, flagged ambiguous when there is more than one.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::GatherReferenceToOverload(CCPPSymbolKey* pcKeys, CCPPSymbol* pcSymbol, int iArguments, SPreprocessedToken* psSource, ECPPUsageType eUsage, CCPPIndexUnit* pcDest)
{
	CArrayInt		aiCandidates;
	CArrayInt		aiAll;
	CCPPSymbol*		pcOverload;
	int				iKey;
	int				iMinimum;
	int				iMaximum;
	bool			bFits;
	CArrayInt*		paiChosen;
	size			i;

	aiCandidates.Init();
	aiAll.Init();
	for (pcOverload = pcSymbol; pcOverload; pcOverload = pcOverload->mpcNext)
	{
		if (!pcKeys->IsFunction(pcOverload))
		{
			continue;
		}
		iKey = GetUnitKey(pcKeys, pcOverload, NULL, pcDest);
		if (iKey >= 0)
		{
			if (aiAll.Find(iKey) == ARRAY_ELEMENT_NOT_FOUND)
			{
				aiAll.Add(iKey);
			}
			bFits = true;
			if ((iArguments >= 0) && pcKeys->GetParameterCounts(pcOverload, &iMinimum, &iMaximum))
			{
				bFits = (iArguments >= iMinimum) && ((iMaximum < 0) || (iArguments <= iMaximum));
			}
			if (bFits && (aiCandidates.Find(iKey) == ARRAY_ELEMENT_NOT_FOUND))
			{
				aiCandidates.Add(iKey);
			}
		}
	}

	paiChosen = (aiCandidates.NumElements() > 0) ? &aiCandidates : &aiAll;
	for (i = 0; i < paiChosen->NumElements(); i++)
	{
		pcDest->AddEntry(paiChosen->GetValue(i), psSource, CPPIR_Reference, (paiChosen->NumElements() > 1) ? CPPIF_AMBIGUOUS : 0, eUsage);
	}
	aiAll.Kill();
	aiCandidates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the symbol with szKey, added if it isn't there yet.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndex::GetSymbolIndex(const char* szKey, ECPPSymbolKind eKind)
{
	size				uiIndex;
	bool				bAdded;
	CCPPIndexSymbol*	pcSymbol;

	uiIndex = mcKeys.FindOrAddIndex(szKey, &bAdded);
	if (bAdded)
	{
		pcSymbol = NewMalloc<CCPPIndexSymbol>();
		pcSymbol->Init(szKey, eKind);
		mapcSymbols.Add(pcSymbol);
	}
	return (int)uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CCPPIndex::GetFileIndex(const char* szFileName)
{
	return (uint32)mcFiles.FindOrAddIndex(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// A name of the symbol in a file, unless the symbol already has one at
// that place.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddLocation(int iSymbol, SCPPIndexLocation* psLocation)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psExisting;
	int64				lliKey;
	int32*				piExisting;
	size				i;

	pcSymbol = mapcSymbols.GetPtr((size)iSymbol);
	lliKey = GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn);
	piExisting = mcLocations.Get(lliKey);
	if (piExisting)
	{
		if (*piExisting == iSymbol)
		{
			return;
		}
		for (i = 0; i < pcSymbol->masLocations.NumElements(); i++)
		{
			psExisting = pcSymbol->masLocations.Get(i);
			if ((psExisting->uiFile == psLocation->uiFile) && (psExisting->iLine == psLocation->iLine) && (psExisting->iColumn == psLocation->iColumn))
			{
				return;
			}
		}
	}

	pcSymbol->masLocations.Add(psLocation);
	if (!piExisting)
	{
		mcLocations.Put(lliKey, &iSymbol);
	}
	else
	{
		mcSharedPlaces.Put(lliKey, &iSymbol);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another symbol is named at the place too: a name in a
// template's or a macro's body that its instances or expansions resolve
// differently (FindFamily's places).  Cheap, unlike FindFamily.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsSharedPlace(SCPPIndexLocation* psLocation)
{
	return mcSharedPlaces.Get(GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn)) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols that are named with pcSymbol by one name in a template's
// declaration, each in an instance of the template: mp->Init() in
// CHolder<M> names CFoo::Init in CHolder<CFoo> and CBar::Init in
// CHolder<CBar>, so each is in the other's family.  The template is
// written once for them all, and a change to how one of them is named or
// called there is a change to all of them.  A macro's body is the same:
// #define CLEAR(o) (o).Init() names each class's Init its expansions
// call (CPPIF_MACRO_BODY).  They are added to paiDest
// (symbol indices, each once, never pcSymbol's own), and the number added
// is returned.  psWhere, if given, is the first place found that pcSymbol
// shares with another.
//
// It is one step: the families of the symbols found aren't looked for.
//
//////////////////////////////////////////////////////////////////////////
size CCPPIndex::FindFamily(CCPPIndexSymbol* pcSymbol, CArrayInt* paiDest, SCPPIndexLocation* psWhere)
{
	CArrayInt64			alliPlaces;
	size				i;
	size				j;
	SCPPIndexLocation*	psLocation;
	CCPPIndexSymbol*	pcOther;
	size				uiFound;
	int64				lliPlace;
	size				uiPlace;

	//The places an instance or a macro's expansion resolved pcSymbol at.  Most symbols have none.
	alliPlaces.Init();
	for (i = 0; i < pcSymbol->masLocations.NumElements(); i++)
	{
		psLocation = pcSymbol->masLocations.Get(i);
		if (psLocation->uiFlags & (CPPIF_INSTANCE | CPPIF_MACRO_BODY))
		{
			alliPlaces.Add(GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn));
		}
	}
	uiFound = 0;
	if (alliPlaces.NumElements() == 0)
	{
		alliPlaces.Kill();
		return 0;
	}
	alliPlaces.QuickSort();

	for (i = 0; i < mapcSymbols.NumElements(); i++)
	{
		pcOther = mapcSymbols.GetPtr(i);
		if ((pcOther == pcSymbol) || (paiDest->Find((int)i) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		for (j = 0; j < pcOther->masLocations.NumElements(); j++)
		{
			psLocation = pcOther->masLocations.Get(j);
			if (!(psLocation->uiFlags & (CPPIF_INSTANCE | CPPIF_MACRO_BODY)))
			{
				continue;
			}
			lliPlace = GetCPPIndexLocationKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn);
			if (alliPlaces.FindInSorted(&lliPlace, &ComparePrimitive<int64>, &uiPlace))
			{
				if (psWhere && (uiFound == 0))
				{
					*psWhere = *psLocation;
				}
				paiDest->Add((int)i);
				uiFound++;
				break;
			}
		}
	}
	alliPlaces.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The member functions that override, or are overridden by, the member
// function pcFunction, with it: those with its name and parameters in its
// class's base classes, and in the classes derived from those and from
// its class.  Only if one of them is virtual.  The symbols' indices are
// added to paiDest.  False (nothing added) if it overrides nothing and
// nothing overrides it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::FindOverrides(CCPPIndexSymbol* pcFunction, CArrayInt* paiDest)
{
	const char*			szKey;
	size				uiName;
	int					iClass;
	int					iMember;
	CChars				szScope;
	CChars				szMember;
	CArrayInt			aiAncestors;
	CArrayInt			aiTops;
	CArrayInt			aiFamily;
	CArrayInt			aiFound;
	bool				bVirtual;
	size				i;
	CCPPIndexSymbol*	pcClass;

	//The key is the class's, then ::, then the name and parameters.
	szKey = pcFunction->mszKey.Text();
	uiName = FindCPPMemberNameStart(szKey);
	if (uiName == 0)
	{
		return false;
	}
	szScope.Init();
	szScope.AppendSubString(szKey, 0, uiName - 2);
	iClass = FindCPPIndexText(&mcKeys, szScope.Text());
	szScope.Kill();
	if (iClass < 0)
	{
		return false;
	}

	//The topmost classes with the function: its class and its bases that have it.  Then their derived classes.
	aiAncestors.Init();
	AddClosure(&mapcSymbols, iClass, true, &aiAncestors);
	aiTops.Init();
	for (i = 0; i < aiAncestors.NumElements(); i++)
	{
		pcClass = mapcSymbols.GetPtr((size)aiAncestors.GetValue(i));
		szMember.Init(pcClass->mszKey);
		szMember.Append(&szKey[uiName - 2]);
		if (mcKeys.HasKey(szMember.Text()))
		{
			aiTops.Add(aiAncestors.GetValue(i));
		}
		szMember.Kill();
	}
	aiFamily.Init();
	for (i = 0; i < aiTops.NumElements(); i++)
	{
		AddClosure(&mapcSymbols, aiTops.GetValue(i), false, &aiFamily);
	}

	aiFound.Init();
	bVirtual = false;
	for (i = 0; i < aiFamily.NumElements(); i++)
	{
		pcClass = mapcSymbols.GetPtr((size)aiFamily.GetValue(i));
		szMember.Init(pcClass->mszKey);
		szMember.Append(&szKey[uiName - 2]);
		iMember = FindCPPIndexText(&mcKeys, szMember.Text());
		if (iMember >= 0)
		{
			aiFound.Add(iMember);
			bVirtual = bVirtual || mapcSymbols.GetPtr((size)iMember)->mbVirtual;
		}
		szMember.Kill();
	}
	if (bVirtual && (aiFound.NumElements() > 1))
	{
		for (i = 0; i < aiFound.NumElements(); i++)
		{
			paiDest->Add(aiFound.GetValue(i));
		}
	}
	else
	{
		bVirtual = false;
	}
	aiFound.Kill();
	aiFamily.Kill();
	aiTops.Kill();
	aiAncestors.Kill();
	return bVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
// iSymbol and, with bBases, every class it derives from, else every class
// derived from it, each added to paiDest once.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::AddClosure(CArrayIndexSymbols* papcSymbols, int iSymbol, bool bBases, CArrayInt* paiDest)
{
	size		uiStart;
	size		i;
	CArrayInt*	paiNext;

	if (paiDest->Find(iSymbol) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	uiStart = paiDest->NumElements();
	paiDest->Add(iSymbol);
	for (; uiStart < paiDest->NumElements(); uiStart++)
	{
		paiNext = bBases ? &papcSymbols->GetPtr((size)paiDest->GetValue(uiStart))->maiBases : &papcSymbols->GetPtr((size)paiDest->GetValue(uiStart))->maiDerived;
		for (i = 0; i < paiNext->NumElements(); i++)
		{
			if (paiDest->Find(paiNext->GetValue(i)) == ARRAY_ELEMENT_NOT_FOUND)
			{
				paiDest->Add(paiNext->GetValue(i));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol named at a place (0 based) in a file: by a name that
// starts there or before it on the line and covers it.  NULL if none.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CCPPIndex::FindSymbolAt(const char* szFileName, int iLine, int iColumn)
{
	int					iFile;
	int					iStart;
	int32*				piSymbol;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;

	iFile = FindCPPIndexText(&mcFiles, szFileName);
	if (iFile < 0)
	{
		return NULL;
	}
	for (iStart = iColumn; (iStart >= 0) && (iColumn - iStart < CPP_INDEX_MAX_NAME_LENGTH); iStart--)
	{
		piSymbol = mcLocations.Get(GetCPPIndexLocationKey((uint32)iFile, iLine, iStart));
		if (piSymbol)
		{
			pcSymbol = mapcSymbols.GetPtr((size)*piSymbol);
			for (i = 0; i < pcSymbol->masLocations.NumElements(); i++)
			{
				psLocation = pcSymbol->masLocations.Get(i);
				if ((psLocation->uiFile == (uint32)iFile) && (psLocation->iLine == iLine) && (psLocation->iColumn == iStart))
				{
					return (iColumn < iStart + psLocation->iLength) ? pcSymbol : NULL;
				}
			}
			return NULL;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A place, as File.cpp:line:column (1 based).
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::PrintPlace(CChars* pszDest, uint32 uiFile, int32 iLine, int32 iColumn)
{
	CFileUtil	cFileUtil;
	CChars		szFile;

	szFile.Init();
	cFileUtil.GetFileName(&szFile, mcFiles.GetKey(uiFile));
	pszDest->Append(szFile);
	szFile.Kill();
	pszDest->Append(':');
	pszDest->Append(iLine + 1);
	pszDest->Append(':');
	pszDest->Append(iColumn + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The part of a file something is about, on its own line: from a place to a line and
// column.
//
//////////////////////////////////////////////////////////////////////////
void CCPPIndex::PrintRange(CChars* pszDest, uint32 uiFile, int32 iFirstLine, int32 iFirstColumn, int32 iLastLine, int32 iLastColumn)
{
	pszDest->Append("  ");
	PrintPlace(pszDest, uiFile, iFirstLine, iFirstColumn);
	pszDest->Append(" to ");
	pszDest->Append(iLastLine + 1);
	pszDest->Append(':');
	pszDest->Append(iLastColumn + 1);
}


//What Print says of a location's flags, in the order it says them.
struct SCPPIndexPrintedFlag
{
	uint16		uiFlag;
	const char*	szName;
};


const SCPPIndexPrintedFlag	gasPrintedFlags[] =
{
	{CPPIF_AMBIGUOUS, " ambiguous"},
	{CPPIF_INSTANCE, " instance"},
	{CPPIF_MACRO, " macro"},
	{CPPIF_MACRO_BODY, " macro-body"},
	{CPPIF_C_LINKAGE, " extern-C"},
	{CPPIF_INTERNAL, " internal"},
	{CPPIF_PRIVATE, " private"},
	{CPPIF_WRITE_READ, " write-read"},
	{CPPIF_TYPEDEF, " typedef"},
};


//////////////////////////////////////////////////////////////////////////
//
// Each symbol and its places, as File.cpp:line:column role (1 based),
// for tests.
//
//////////////////////////////////////////////////////////////////////////
char* CCPPIndex::Print(CChars* pszDest)
{
	size				i;
	size				j;
	size				k;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SCPPIndexSuppression*	psSuppression;
	SCPPIndexThreadMark*	psMark;

	for (i = 0; i < mapcSymbols.NumElements(); i++)
	{
		pcSymbol = mapcSymbols.GetPtr(i);
		pszDest->Append(pcSymbol->mszKey);
		pszDest->AppendNewLine();
		for (j = 0; j < pcSymbol->masLocations.NumElements(); j++)
		{
			psLocation = pcSymbol->masLocations.Get(j);
			pszDest->Append("  ");
			PrintPlace(pszDest, psLocation->uiFile, psLocation->iLine, psLocation->iColumn);
			pszDest->Append((psLocation->uiRole == CPPIR_Definition) ? " definition" : (psLocation->uiRole == CPPIR_Declaration) ? " declaration" : " reference");
			for (k = 0; k < sizeof(gasPrintedFlags) / sizeof(SCPPIndexPrintedFlag); k++)
			{
				if (psLocation->uiFlags & gasPrintedFlags[k].uiFlag)
				{
					pszDest->Append(gasPrintedFlags[k].szName);
				}
			}
			pszDest->AppendNewLine();
		}
	}
	for (i = 0; i < masSuppressions.NumElements(); i++)
	{
		psSuppression = masSuppressions.Get(i);
		pszDest->Append("//noinspection ");
		pszDest->Append(psSuppression->szNames);
		pszDest->AppendNewLine();
		PrintRange(pszDest, psSuppression->uiFile, psSuppression->iFirstLine, psSuppression->iFirstColumn, psSuppression->iLastLine, psSuppression->iLastColumn);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < masThreadMarks.NumElements(); i++)
	{
		psMark = masThreadMarks.Get(i);
		pszDest->Append(GetCPPThreadMarkName((ECPPThreadMark)psMark->uiKind));
		pszDest->Append('(');
		pszDest->Append(psMark->szThread);
		pszDest->Append(") ");
		PrintPlace(pszDest, psMark->uiFile, psMark->iLine, psMark->iColumn);
		pszDest->AppendNewLine();
		PrintRange(pszDest, psMark->uiFile, psMark->iFirstLine, psMark->iFirstColumn, psMark->iLastLine, psMark->iLastColumn);
		pszDest->Append(' ');
		pszDest->Append(psMark->bInBody ? "(in a body)" : (psMark->iSymbol >= 0) ? mapcSymbols.GetPtr((size)psMark->iSymbol)->mszKey.Text() : "(none)");
		pszDest->AppendNewLine();
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether fTest is true of pcClass, given pvWith, or of a class it
// derives from at any depth (maiBases), CPP_INDEX_MOST_BASE_DEPTH up.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::AnyBase(CCPPIndexSymbol* pcClass, FCPPIndexClassTest fTest, const void* pvWith)
{
	return AnyBaseFrom(pcClass, fTest, pvWith, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// AnyBase, iDepth classes up already.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::AnyBaseFrom(CCPPIndexSymbol* pcClass, FCPPIndexClassTest fTest, const void* pvWith, int iDepth)
{
	size	i;
	int		iBase;

	if (fTest(pcClass, pvWith))
	{
		return true;
	}
	if (iDepth >= CPP_INDEX_MOST_BASE_DEPTH)
	{
		return false;
	}
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		iBase = pcClass->maiBases.GetValue(i);
		if ((iBase >= 0) && AnyBaseFrom(GetSymbol((size)iBase), fTest, pvWith, iDepth + 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is pvSymbol, AnyBase's test for IsDerivedFrom.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCPPIndexSameSymbol(CCPPIndexSymbol* pcClass, const void* pvSymbol)
{
	return pcClass == pvSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is pcBase or derives from it at any depth.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPIndex::IsDerivedFrom(CCPPIndexSymbol* pcClass, CCPPIndexSymbol* pcBase)
{
	return AnyBaseFrom(pcClass, IsCPPIndexSameSymbol, pcBase, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CCPPIndex::FindSymbol(const char* szKey)
{
	int	iIndex;

	iIndex = FindCPPIndexText(&mcKeys, szKey);
	return (iIndex >= 0) ? mapcSymbols.GetPtr((size)iIndex) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the symbol szKey (GetSymbol's), -1 if there is none; none
// is added.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndex::FindSymbolIndex(const char* szKey)
{
	return FindCPPIndexText(&mcKeys, szKey);
}


size CCPPIndex::NumSymbols(void) const { return mapcSymbols.NumElements(); }
CCPPIndexSymbol* CCPPIndex::GetSymbol(size uiIndex) { return mapcSymbols.GetPtr(uiIndex); }
size CCPPIndex::NumFiles(void) const { return mcFiles.NumElements(); }
const char* CCPPIndex::GetFileName(size uiFile) { return mcFiles.GetKey(uiFile); }


//////////////////////////////////////////////////////////////////////////
//
// The index of the file szFileName (SCPPIndexLocation's uiFile), -1 if the
// index has none of it.  Its name as given, else one that differs from it
// only in case (a path typed on Windows), the first of those.
//
//////////////////////////////////////////////////////////////////////////
int CCPPIndex::FindFileIndex(const char* szFileName)
{
	int		iFile;
	size	i;

	iFile = FindCPPIndexText(&mcFiles, szFileName);
	for (i = 0; (iFile < 0) && (i < mcFiles.NumElements()); i++)
	{
		if (StringInsensitiveCompare(mcFiles.GetKey(i), szFileName) == 0)
		{
			iFile = (int)i;
		}
	}
	return iFile;
}

