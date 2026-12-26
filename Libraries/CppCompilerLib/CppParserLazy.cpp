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
#include "CppParser.h"
#include "CPPSyntaxes.h"
#include "CPPSyntaxBlock.h"
#include "SourceFile.h"
#include "CPPHeaderIndex.h"


//The most variants of a header declaration (a header included with other macros) tried at one place; past them the
//declaration is parsed, as it is the first time it is seen.
#define CPP_PARSER_LAZY_VARIANTS	16


//////////////////////////////////////////////////////////////////////////
//
// Header declarations the index has seen are left unparsed, their names
// declared as lazy symbols, until one is looked up (CCPPScope::LoadLazy).
// NULL parses everything.  A build's units both read the index and add to
// it.  With bReads false the unit parses everything and only adds what it
// parsed; with bAdds false it only reads what is there, so what it leaves
// unparsed doesn't depend on which other units have been parsed since.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::SetHeaderIndex(CCPPHeaderIndex* pcIndex, bool bReads, bool bAdds)
{
	mpcHeaderIndex = pcIndex;
	mbHeaderReads = bReads;
	mbHeaderAdds = bAdds;
}


//////////////////////////////////////////////////////////////////////////
//
// None of these headers' declarations is left unparsed, whatever the header
// index has (full paths, the names their source files have, which the
// caller keeps until the unit is parsed): a header the unit is parsed for
// itself, as one being edited is.  NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::SetWholeHeaders(CArrayChars* paszHeaders)
{
	mpaszWholeHeaders = paszHeaders;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the header is one that is parsed whole (SetWholeHeaders).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::IsWholeHeader(CSourceFile* pcFile)
{
	size	i;

	if (mpaszWholeHeaders)
	{
		for (i = 0; i < mpaszWholeHeaders->NumElements(); i++)
		{
			if (mpaszWholeHeaders->Get(i)->Equals(pcFile->FullName()))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPParser::NumLazySkipped(void) const
{
	return muiLazySkipped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPParser::NumLazyLoaded(void) const
{
	return muiLazyLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the lazy declarations used were read as parsed before (their
// blocks), not parsed.
//
//////////////////////////////////////////////////////////////////////////
size CCPPParser::NumLazyRead(void) const
{
	return muiLazyRead;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens iFirst to iLast (inclusive) are a header's own (tokens
// made by macros are allowed after the first), and a hash of their text.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::HeaderTokens(int iFirst, int iLast, CSourceFile** ppcFile, uint64* puiHash)
{
	SPreprocessedToken*	psSource;
	CSourceFile*		pcFile;
	uint64				uiHash;
	int					i;

	pcFile = NULL;
	uiHash = FNV_HASH64_START;
	for (i = iFirst; i <= iLast; i++)
	{
		psSource = mpcTokeniser->GetSource(mpcTokeniser->Get(i));
		if (!psSource)
		{
			return false;
		}
		if (psSource->iExpansion < 0)
		{
			if (!psSource->pcFile)
			{
				return false;
			}
			if (!pcFile)
			{
				pcFile = psSource->pcFile;
				if (pcFile->IsTranslationUnit())
				{
					return false;
				}
			}
			else if (psSource->pcFile != pcFile)
			{
				return false;
			}
		}
		else if (i == iFirst)
		{
			return false;
		}
		uiHash = FNVHash64(psSource->szText, psSource->uiLength, uiHash);
		uiHash = FNVMix64(uiHash, ' ');
	}
	*ppcFile = pcFile;
	*puiHash = uiHash;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A namespace declaration of a header that names a class, enum, typedef,
// template or function (and declares no variable), or defines a member
// function outside its class, can be left unparsed; but not the definition
// of a function that isn't inline, which the unit must define, nor one
// bWrong says something in was wrong (a statement was skipped): every unit
// that includes it parses it and says so.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::RecordHeaderDeclaration(int iFirst, int iLast, CCPPSyntaxDeclaration* pcDeclaration, CArrayTemplate<CCPPSymbol*>* papcDeclared, bool bWrong)
{
	SPreprocessedToken*		psSource;
	CSourceFile*			pcFile;
	uint64					uiHash;
	char*					szFile;
	SCPPHeaderDeclaration*	psRecord;
	CCPPSymbol*				pcSymbol;
	CCPPSymbol*				pcClass;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	ECPPSyntax				eKind;
	bool					bLazy;
	char*					szName;
	size					i;

	if ((iLast < iFirst) || !HeaderTokens(iFirst, iLast, &pcFile, &uiHash))
	{
		return;
	}
	psSource = mpcTokeniser->GetSource(mpcTokeniser->Get(iFirst));
	szFile = pcFile->FullName();
	mpcHeaderIndex->Lock();
	for (psRecord = mpcHeaderIndex->Get(szFile, psSource->iLine, psSource->iColumn); psRecord; psRecord = psRecord->psNext)
	{
		if ((psRecord->uiTokens == (uint32)(iLast - iFirst + 1)) && (psRecord->uiHash == uiHash))
		{
			break;
		}
	}
	mpcHeaderIndex->Unlock();
	if (psRecord)
	{
		return;
	}

	eKind = pcDeclaration->GetKind();
	bLazy = ((eKind == CPPS_SimpleDeclaration) || (eKind == CPPS_FunctionDefinition) || (eKind == CPPS_TemplateDeclaration) || (eKind == CPPS_AliasDeclaration)) && (papcDeclared->NumElements() > 0) && !bWrong;
	for (i = 0; bLazy && (i < papcDeclared->NumElements()); i++)
	{
		pcSymbol = *papcDeclared->Get(i);
		switch (pcSymbol->meKind)
		{
		case CPPSK_Class:
		case CPPSK_Enum:
		case CPPSK_Typedef:
		case CPPSK_ClassTemplate:
		case CPPSK_AliasTemplate:
		case CPPSK_Function:
		case CPPSK_FunctionTemplate:
		case CPPSK_Enumerator:
			break;
		default:
			bLazy = false;
			break;
		}
		if (!mpcTokeniser->GetIdentifier(pcSymbol->mlliName))
		{
			bLazy = false;
		}
		//A name introduced by a friend or a forward declaration (class X;) is the same symbol as its definition
		//elsewhere: the declaration stays parsed so the name is declared where it was.
		if (pcSymbol->mpcDeclaration && (pcSymbol->mpcDeclaration->GetKind() == CPPS_ElaboratedTypeSpecifier))
		{
			bLazy = false;
		}
	}

	//A member function defined outside its class declares no name: it is parsed after the class.
	pcClass = NULL;
	if (!bWrong && (papcDeclared->NumElements() == 0) && ((eKind == CPPS_FunctionDefinition) || (eKind == CPPS_TemplateDeclaration)))
	{
		pcClass = MemberDefinitionClass(pcDeclaration);
		if (pcClass)
		{
			bLazy = true;
		}
	}

	//A function defined in a header that isn't inline (or constexpr, or a template) is defined by every unit that
	//includes it, whether the unit uses it or not: it is always parsed.  The generator's rule is the same
	//(CCPPUnit::Function: inline functions are generated when first called, the others where they are defined).
	if (bLazy && (eKind == CPPS_FunctionDefinition))
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcDeclaration)->mpcSpecifiers;
		if (!pcSpecifiers || !(pcSpecifiers->muiFlags & (CPPDS_INLINE | CPPDS_CONSTEXPR)))
		{
			bLazy = false;
			pcClass = NULL;
		}
	}

	psRecord = mpcHeaderIndex->New();
	psRecord->uiTokens = (uint32)(iLast - iFirst + 1);
	psRecord->uiHash = uiHash;
	psRecord->bLazy = bLazy;
	if (pcClass)
	{
		psRecord->szClass.Append(mpcTokeniser->GetIdentifier(pcClass->mlliName));
	}
	for (i = 0; bLazy && (i < papcDeclared->NumElements()); i++)
	{
		pcSymbol = *papcDeclared->Get(i);
		szName = mpcTokeniser->GetIdentifier(pcSymbol->mlliName);
		psRecord->aszNames.Add(szName);
		psRecord->aiKinds.Add((int)pcSymbol->meKind);
	}

	//A declaration later units leave unparsed is kept as it was parsed here, to be read where one of them uses it.
	if (bLazy)
	{
		CCPPSyntaxBlockWriter::Write(mpcTree, pcDeclaration, mpcSymbols->GetGlobalScope(), &psRecord->auiBlock, NULL, mpcScope);
	}
	mpcHeaderIndex->Publish(szFile, psSource->iLine, psSource->iColumn, psRecord);
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration at the current token, if the index has seen it (the same
// tokens) and it can be left unparsed: a placeholder takes its place and
// its names are declared as lazy symbols.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::SkipLazy(CArraySyntax* papcDeclarations, CCPPSyntax* pcParent)
{
	SPreprocessedToken*			psSource;
	SCPPHeaderDeclaration*		psRecord;
	CCPPSyntaxLazyDeclaration*	pcLazy;
	CCPPSyntaxLazyDeclaration*	pcClass;
	CCPPSyntaxLazyDeclaration**	ppcMember;
	CCPPSymbol*					pcSymbol;
	CSourceFile*				pcFile;
	SCPPParserPosition			sEnd;
	uint64						uiHash;
	int							iFirst;
	int							iLast;
	size						i;
	SCPPHeaderDeclaration*		apsVariants[CPP_PARSER_LAZY_VARIANTS];
	size						uiVariants;

	iFirst = CurrentToken();
	if (IsHalf() || (iFirst >= NumTokens()))
	{
		return false;
	}
	psSource = mpcTokeniser->GetSource(mpcTokeniser->Get(iFirst));
	if (!psSource || !psSource->pcFile || psSource->pcFile->IsTranslationUnit() || (psSource->iExpansion >= 0) || IsWholeHeader(psSource->pcFile))
	{
		return false;
	}
	//The first variant whose tokens are the ones here.  The variants are taken from the index while it is locked;
	//they don't change once in it.
	mpcHeaderIndex->Lock();
	uiVariants = 0;
	for (psRecord = mpcHeaderIndex->Get(psSource->pcFile->FullName(), psSource->iLine, psSource->iColumn); psRecord && (uiVariants < CPP_PARSER_LAZY_VARIANTS); psRecord = psRecord->psNext)
	{
		apsVariants[uiVariants] = psRecord;
		uiVariants++;
	}
	mpcHeaderIndex->Unlock();
	psRecord = NULL;
	for (i = 0; i < uiVariants; i++)
	{
		iLast = iFirst + (int)apsVariants[i]->uiTokens - 1;
		if ((iLast < NumTokens()) && HeaderTokens(iFirst, iLast, &pcFile, &uiHash) && (uiHash == apsVariants[i]->uiHash))
		{
			psRecord = apsVariants[i];
			break;
		}
	}
	if (!psRecord || !psRecord->bLazy)
	{
		return false;
	}
	//A class declared here before (class X;) may have been kept by whatever found it, which would not
	//parse the definition when it needs the members.
	for (i = 0; i < psRecord->aszNames.NumElements(); i++)
	{
		if (((psRecord->aiKinds.GetValue(i) == CPPSK_Class) || (psRecord->aiKinds.GetValue(i) == CPPSK_ClassTemplate)) && HasParsedSymbol(psRecord->aszNames.GetText(i)))
		{
			return false;
		}
	}
	pcClass = NULL;
	if (!psRecord->szClass.Empty())
	{
		//Only while its class is unparsed; otherwise it is parsed now, as it would be.
		pcClass = UnloadedClass(psRecord->szClass.Text());
		if (!pcClass)
		{
			return false;
		}
	}

	pcLazy = mpcMemory->Create<CCPPSyntaxLazyDeclaration>(pcParent);
	pcLazy->SetTokens(iFirst, iLast);
	pcLazy->mpapcOwner = papcDeclarations;
	pcLazy->muiIndex = papcDeclarations->NumElements();
	pcLazy->mpsRecord = psRecord;
	pcLazy->mpcScope = mpcScope;
	pcLazy->miPack = miPack;
	papcDeclarations->Add(pcLazy);
	if (pcClass)
	{
		ppcMember = &pcClass->mpcMembers;
		while (*ppcMember)
		{
			ppcMember = &(*ppcMember)->mpcNextMember;
		}
		*ppcMember = pcLazy;
	}
	for (i = 0; i < psRecord->aszNames.NumElements(); i++)
	{
		pcSymbol = mpcSymbols->CreateSymbol(mpcTokeniser->GetIdentifierID(psRecord->aszNames.GetText(i)), (ECPPSymbolKind)psRecord->aiKinds.GetValue(i), pcLazy, mpcScope);
		pcSymbol->mpcLazy = pcLazy;
		pcSymbol->mpcLoader = this;
		mpcScope->Add(pcSymbol);
	}

	muiLazySkipped++;
	sEnd.iToken = iLast + 1;
	sEnd.bHalf = false;
	Rewind(sEnd);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Two lazy declarations by where they start.
//
//////////////////////////////////////////////////////////////////////////
static int CompareCPPLazyDeclarations(const void* pvLeft, const void* pvRight)
{
	int32	iLeft;
	int32	iRight;

	iLeft = (*((CCPPSyntaxLazyDeclaration**)pvLeft))->miFirstToken;
	iRight = (*((CCPPSyntaxLazyDeclaration**)pvRight))->miFirstToken;
	return (iLeft < iRight) ? -1 : ((iLeft > iRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The name's lazy symbols in pcScope are taken out and their declarations
// parsed, in the order they were in, which declares the real symbols.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::LoadLazy(CCPPScope* pcScope, int64 lliName)
{
	CCPPSymbol**						ppcFirst;
	CCPPSymbol*							pcSymbol;
	CCPPSymbol*							pcReal;
	CCPPSymbol*							pcLast;
	CArrayTemplate<CCPPSyntaxLazyDeclaration*>	apcLazy;
	CCPPSyntaxLazyDeclaration*			pcLazy;
	size								i;

	ppcFirst = pcScope->mcSymbols.Get(lliName);
	if (!ppcFirst)
	{
		return;
	}

	//The chain without its lazy symbols.
	apcLazy.Init();
	pcReal = NULL;
	pcLast = NULL;
	for (pcSymbol = *ppcFirst; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if (pcSymbol->mpcLazy)
		{
			pcLazy = pcSymbol->mpcLazy;
			apcLazy.AddIfUnique(&pcLazy);
		}
		else
		{
			if (pcLast)
			{
				pcLast->mpcNext = pcSymbol;
			}
			else
			{
				pcReal = pcSymbol;
			}
			pcLast = pcSymbol;
		}
	}
	if (pcLast)
	{
		pcLast->mpcNext = NULL;
	}
	pcScope->mcSymbols.Put(lliName, &pcReal);

	//In the order they were declared.
	apcLazy.QuickSort(&CompareCPPLazyDeclarations);
	for (i = 0; i < apcLazy.NumElements(); i++)
	{
		pcLazy = *apcLazy.Get(i);
		if (!pcLazy->mbLoaded)
		{
			LoadDeclaration(pcLazy);
		}
	}
	apcLazy.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a lazy declaration as it was parsed before (its block, kept by the
// header index), in place of the placeholder.  False if it has no block, or
// the block can't be read here (it is parsed instead).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::ReadDeclaration(CCPPSyntaxLazyDeclaration* pcLazy)
{
	CArrayUint8*	pauiBlock;
	CCPPSyntax*		pcDeclaration;

	pauiBlock = pcLazy->mpsRecord ? &pcLazy->mpsRecord->auiBlock : NULL;
	if (!pauiBlock || (pauiBlock->NumElements() == 0))
	{
		return false;
	}
	pcDeclaration = CCPPSyntaxBlockReader::Read(pauiBlock->GetData(), pauiBlock->NumElements(), mpcTree, pcLazy->miFirstToken, mpcSymbols->GetGlobalScope(), pcLazy->mpcParent, this, NULL, pcLazy->mpcScope);
	if (!pcDeclaration || (pcDeclaration->miLastToken != pcLazy->miLastToken))
	{
		return false;
	}
	pcLazy->mpapcOwner->SetPtr(pcLazy->muiIndex, pcDeclaration);
	muiLazyRead++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a lazy declaration as it was parsed before if it can be
// (ReadDeclaration), otherwise parses it where it was in its namespace,
// with the parser as it was there, and puts it in place of the
// placeholder.  The parser is put back as it was.  Then its class's member
// functions defined outside it are loaded.  Once the unit is parsed, its
// names are unbound here as the others were then (UnbindSpecialisedMembers).
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::LoadDeclaration(CCPPSyntaxLazyDeclaration* pcLazy)
{
	SCPPParserPosition				sPosition;
	SCPPParserPosition				sStart;
	SCPPParserState					sState;
	bool							bMemberName;
	int								iTentative;
	bool							bFailed;
	int								iPack;
	CArrayDeferredBodies			acDeferred;
	size							uiDeferredNext;
	CArrayTemplate<CCPPSymbol*>*	papcRecorded;
	CCPPScope*						pcRecordScope;
	CCPPSyntaxDeclaration*			pcDeclaration;
	size							uiSyntaxes;

	pcLazy->mbLoaded = true;
	muiLazyLoaded++;
	uiSyntaxes = mpcMemory->NumSyntaxes();
	if (ReadDeclaration(pcLazy))
	{
		if (mbParsed)
		{
			UnbindSpecialisedMembers(uiSyntaxes);
		}
		LoadMembers(pcLazy);
		return;
	}

	sPosition = Mark();
	sState = SaveState();
	bMemberName = mbMemberName;
	iTentative = miTentative;
	bFailed = mbFailed;
	iPack = miPack;
	acDeferred = macDeferred;
	uiDeferredNext = muiDeferredNext;
	macDeferred.Init();
	muiDeferredNext = 0;
	papcRecorded = mpapcRecorded;
	pcRecordScope = mpcRecordScope;

	mpcScope = pcLazy->mpcScope;
	miClassDepth = 0;
	mbNoGreater = false;
	mbMemberName = false;
	miTentative = 0;
	mbFailed = false;
	mbDeclaringTemplate = false;
	miPack = pcLazy->miPack;
	mpapcRecorded = NULL;
	mpcRecordScope = NULL;
	sStart.iToken = pcLazy->miFirstToken;
	sStart.bHalf = false;
	Rewind(sStart);

	pcDeclaration = ParseDeclaration(pcLazy->mpcParent, CPPDC_Namespace);
	if (pcDeclaration && (PreviousToken() == pcLazy->miLastToken))
	{
		pcLazy->mpapcOwner->SetPtr(pcLazy->muiIndex, pcDeclaration);
	}

	macDeferred.Kill();
	macDeferred = acDeferred;
	muiDeferredNext = uiDeferredNext;
	mpapcRecorded = papcRecorded;
	mpcRecordScope = pcRecordScope;
	miPack = iPack;
	mbFailed = bFailed;
	miTentative = iTentative;
	mbMemberName = bMemberName;
	RestoreState(&sState);
	Rewind(sPosition);
	if (mbParsed)
	{
		UnbindSpecialisedMembers(uiSyntaxes);
	}

	LoadMembers(pcLazy);
}


//////////////////////////////////////////////////////////////////////////
//
// The member functions of a lazy class defined outside it, loaded after it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPParser::LoadMembers(CCPPSyntaxLazyDeclaration* pcLazy)
{
	CCPPSyntaxLazyDeclaration*	pcMember;

	//noinspection ListByHand: syntax nodes are the tree's; an array for each class's few outside members would be one more allocation each.
	for (pcMember = pcLazy->mpcMembers; pcMember; pcMember = pcMember->mpcNextMember)
	{
		if (!pcMember->mbLoaded)
		{
			LoadDeclaration(pcMember);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class of a member function defined outside it, as in
// template<class M> void CArrayTemplate<M>::Add(M* pv) { ... }, if the class is in the
// current namespace.
//
//////////////////////////////////////////////////////////////////////////
CCPPSymbol* CCPPParser::MemberDefinitionClass(CCPPSyntaxDeclaration* pcDeclaration)
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxName*					pcName;
	CCPPSyntaxNameComponent*		pcClass;
	CCPPSymbol*						pcSymbol;

	while (pcDeclaration && (pcDeclaration->GetKind() == CPPS_TemplateDeclaration))
	{
		pcDeclaration = ((CCPPSyntaxTemplateDeclaration*)pcDeclaration)->mpcDeclaration;
	}
	if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_FunctionDefinition))
	{
		return NULL;
	}
	pcFunction = (CCPPSyntaxFunctionDefinition*)pcDeclaration;
	pcName = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetName() : NULL;
	if (!pcName || pcName->mbGlobal || (pcName->macpComponents.NumElements() != 2))
	{
		return NULL;
	}
	pcClass = (CCPPSyntaxNameComponent*)pcName->macpComponents.GetPtr(0);
	pcSymbol = pcClass->mpcSymbol;
	if (!pcSymbol || (pcSymbol->mpcScope != mpcScope) || ((pcSymbol->meKind != CPPSK_Class) && (pcSymbol->meKind != CPPSK_ClassTemplate)) || !mpcTokeniser->GetIdentifier(pcSymbol->mlliName))
	{
		return NULL;
	}
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The current scope has a parsed declaration of szName.  Nothing is loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPParser::HasParsedSymbol(const char* szName)
{
	CCPPSymbol**	ppcSymbol;
	CCPPSymbol*		pcSymbol;

	ppcSymbol = mpcScope->mcSymbols.Get(mpcTokeniser->GetIdentifierID((char*)szName));
	if (!ppcSymbol)
	{
		return false;
	}
	for (pcSymbol = *ppcSymbol; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if (!pcSymbol->mpcLazy)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The unparsed declaration of the class szName in the current scope, or NULL if
// the class is parsed (or there is no such class).  Nothing is loaded.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxLazyDeclaration* CCPPParser::UnloadedClass(const char* szName)
{
	CCPPSymbol**	ppcSymbol;
	CCPPSymbol*		pcSymbol;

	ppcSymbol = mpcScope->mcSymbols.Get(mpcTokeniser->GetIdentifierID((char*)szName));
	if (!ppcSymbol)
	{
		return NULL;
	}
	for (pcSymbol = *ppcSymbol; pcSymbol; pcSymbol = pcSymbol->mpcNext)
	{
		if (pcSymbol->mpcLazy && !pcSymbol->mpcLazy->mbLoaded && ((pcSymbol->meKind == CPPSK_Class) || (pcSymbol->meKind == CPPSK_ClassTemplate)))
		{
			return pcSymbol->mpcLazy;
		}
	}
	return NULL;
}
