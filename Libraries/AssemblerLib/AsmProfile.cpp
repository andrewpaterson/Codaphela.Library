/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/TextFile.h"
#include "BaseLib/Logger.h"
#include "AsmProfile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::Init(void)
{
	SAsmCallTreeNode*	psRoot;

	mcFunctions.Init();
	mcLines.Init();
	mcCallSites.Init();
	mcLineEntries.Init();
	mbLineEntries = false;
	mulliCycles = 0;
	masTree.Init();
	maszTreeLabels.Init();
	mcTreeLabels.Init();
	psRoot = masTree.Add();
	if (psRoot == NULL)
	{
		gcLogger.Error2(__METHOD__, " Cannot add the call tree's root.", NULL);
		return;
	}
	memset(psRoot, 0, sizeof(SAsmCallTreeNode));
	psRoot->uiLabel = ASM_TREE_NO_LABEL;
	psRoot->iParent = -1;
	psRoot->iFirstChild = -1;
	psRoot->iNext = -1;
	psRoot->iLastFound = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::Kill(void)
{
	mcTreeLabels.Kill();
	maszTreeLabels.Kill();
	masTree.Kill();
	mcLineEntries.Kill();
	mcCallSites.Kill();
	mcLines.Kill();
	mcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run's cycles, added to those of the runs before.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::AddCycles(uint64 ulliCycles)
{
	mulliCycles += ulliCycles;
}


//////////////////////////////////////////////////////////////////////////
//
// A run of a line in a function (szKey, LineKey's), added to the runs
// before.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::AddLine(const char* szKey, SAsmLineProfile* psRun)
{
	SAsmLineProfile*	psLine;

	mbLineEntries = false;
	psLine = mcLines.Get(szKey);
	if (!psLine)
	{
		psLine = mcLines.Put(szKey);
		memset(psLine, 0, sizeof(SAsmLineProfile));
	}
	psLine->ulliEntries += psRun->ulliEntries;
	psLine->ulliInstructions += psRun->ulliInstructions;
	psLine->ulliCycles += psRun->ulliCycles;
	psLine->ulliRuntimeCycles += psRun->ulliRuntimeCycles;
}


//////////////////////////////////////////////////////////////////////////
//
// A run's calls of a function from a line (szKey: the callee's LineKey
// with the calling line), added to the runs before.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::AddCallSite(const char* szKey, uint64 ulliCalls, uint64 ulliCycles)
{
	SAsmCallSiteProfile*	psCallSite;

	psCallSite = mcCallSites.Get(szKey);
	if (!psCallSite)
	{
		psCallSite = mcCallSites.Put(szKey);
		memset(psCallSite, 0, sizeof(SAsmCallSiteProfile));
	}
	psCallSite->ulliCalls += ulliCalls;
	psCallSite->ulliCycles += ulliCycles;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's key: "label\tline\tfile".
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::LineKey(CChars* pszKey, const char* szLabel, const char* szFile, uint32 uiLine)
{
	pszKey->Init(szLabel);
	pszKey->Append('\t');
	pszKey->Append((int64)uiLine);
	pszKey->Append('\t');
	pszKey->Append(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The function's profile, an empty one if it has none.
//
//////////////////////////////////////////////////////////////////////////
SAsmFunctionProfile* CAsmProfile::PutFunction(const char* szLabel)
{
	SAsmFunctionProfile*	psProfile;

	psProfile = mcFunctions.Get(szLabel);
	if (!psProfile)
	{
		psProfile = mcFunctions.Put(szLabel);
		memset(psProfile, 0, sizeof(SAsmFunctionProfile));
	}
	return psProfile;
}


//////////////////////////////////////////////////////////////////////////
//
// The profile of a line of szFile in the function, an empty one if it has
// none.
//
//////////////////////////////////////////////////////////////////////////
SAsmLineProfile* CAsmProfile::PutLine(const char* szLabel, const char* szFile, uint32 uiLine)
{
	SAsmLineProfile*	psLine;
	CChars				szKey;

	mbLineEntries = false;
	LineKey(&szKey, szLabel, szFile, uiLine);
	psLine = mcLines.Get(szKey.Text());
	if (!psLine)
	{
		psLine = mcLines.Put(szKey.Text());
		memset(psLine, 0, sizeof(SAsmLineProfile));
	}
	szKey.Kill();
	return psLine;
}


//////////////////////////////////////////////////////////////////////////
//
// How often the line's code was entered in all the functions it is in
// (code inlined into others is a line of its callee), 0 for none.
//
//////////////////////////////////////////////////////////////////////////
uint64 CAsmProfile::LineEntries(const char* szFile, uint32 uiLine)
{
	SMapIterator		sIterator;
	char*				szKey;
	const char*			szTab;
	SAsmLineProfile*	psLine;
	uint64*				pulliEntries;
	size				uiKeySize;
	size				uiDataSize;
	bool				bMore;
	CChars				szLineKey;

	if (!mbLineEntries)
	{
		mcLineEntries.Kill();
		mcLineEntries.Init();
		for (bMore = mcLines.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize); bMore; bMore = mcLines.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize))
		{
			szTab = strchr(szKey, '\t');
			if (!szTab)
			{
				continue;
			}
			pulliEntries = mcLineEntries.Get(szTab + 1);
			if (!pulliEntries)
			{
				pulliEntries = mcLineEntries.Put(szTab + 1);
				*pulliEntries = 0;
			}
			*pulliEntries += psLine->ulliEntries;
		}
		mbLineEntries = true;
	}
	szLineKey.Init();
	szLineKey.Append((int64)uiLine);
	szLineKey.Append('\t');
	szLineKey.Append(szFile);
	pulliEntries = mcLineEntries.Get(szLineKey.Text());
	szLineKey.Kill();
	return pulliEntries ? *pulliEntries : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The profile of a line of szFile in the function, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SAsmLineProfile* CAsmProfile::GetLine(const char* szLabel, const char* szFile, uint32 uiLine)
{
	SAsmLineProfile*	psLine;
	CChars				szKey;

	LineKey(&szKey, szLabel, szFile, uiLine);
	psLine = mcLines.Get(szKey.Text());
	szKey.Kill();
	return psLine;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls of szCallee from a source line (with everything they called),
// or NULL.
//
//////////////////////////////////////////////////////////////////////////
SAsmCallSiteProfile* CAsmProfile::GetCallSite(const char* szCallee, const char* szFile, uint32 uiLine)
{
	SAsmCallSiteProfile*	psCallSite;
	CChars						szKey;

	LineKey(&szKey, szCallee, szFile, uiLine);
	psCallSite = mcCallSites.Get(szKey.Text());
	szKey.Kill();
	return psCallSite;
}


//////////////////////////////////////////////////////////////////////////
//
// Removes the function's lines (its code changed).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::ForgetLines(const char* szLabel)
{
	CArrayChars		aszKeys;
	SMapIterator	sIterator;
	char*			szKey;
	void*			pvData;
	size			uiKeySize;
	size			uiDataSize;
	size			uiLabel;
	size			ui;
	bool			bMore;

	aszKeys.Init();
	uiLabel = strlen(szLabel);
	for (bMore = mcLines.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, &pvData, &uiDataSize); bMore; bMore = mcLines.Iterate(&sIterator, (void**)&szKey, &uiKeySize, &pvData, &uiDataSize))
	{
		if ((strncmp(szKey, szLabel, uiLabel) == 0) && (szKey[uiLabel] == '\t'))
		{
			aszKeys.Add(szKey);
		}
	}
	for (ui = 0; ui < aszKeys.NumElements(); ui++)
	{
		mcLines.Remove(aszKeys.GetText(ui));
	}
	mbLineEntries = false;
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions get the line table's fingerprints.  One whose profile was
// of other code (another hash) starts again.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::Fingerprints(CAsmLineTable* pcLines)
{
	SAsmLineFingerprint*	psFingerprint;
	SAsmFunctionProfile*	psProfile;
	size					ui;

	for (ui = 0; ui < pcLines->NumFingerprints(); ui++)
	{
		psFingerprint = pcLines->GetFingerprint(ui);
		psProfile = mcFunctions.Get(psFingerprint->szLabel.Text());
		if (!psProfile)
		{
			continue;
		}
		if ((psProfile->uiHash != 0) && (psProfile->uiHash != psFingerprint->uiHash))
		{
			Forget(psProfile, psFingerprint->szLabel.Text());
		}
		psProfile->uiHash = psFingerprint->uiHash;
		psProfile->iTime = psFingerprint->iTime;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function's code changed: what was measured of it is dropped, its
// lines, and the call tree's nodes for it and under it.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::Forget(SAsmFunctionProfile* psProfile, const char* szLabel)
{
	memset(psProfile, 0, sizeof(SAsmFunctionProfile));
	ForgetLines(szLabel);
	ForgetTree(szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// The call tree's nodes for the function, and those under them, count
// nothing.  They stay, empty, as nodes are found by index (Write leaves
// them out).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::ForgetTree(const char* szLabel)
{
	CArrayTemplate<bool>	abForgotten;
	SAsmCallTreeNode*		psNode;
	uint32*					puiLabel;
	bool					bForgotten;
	size					ui;

	puiLabel = mcTreeLabels.Get(szLabel);
	if (!puiLabel)
	{
		return;
	}
	abForgotten.Init();
	abForgotten.GrowToAtLeastNumElements(masTree.NumElements(), true, 0);
	for (ui = 1; ui < masTree.NumElements(); ui++)
	{
		psNode = masTree.Get(ui);
		bForgotten = (psNode->uiLabel == *puiLabel) || *abForgotten.Get((size)psNode->iParent);
		*abForgotten.Get(ui) = bForgotten;
		if (bForgotten)
		{
			psNode->ulliCalls = 0;
			psNode->ulliCycles = 0;
			psNode->ulliOwnCycles = 0;
		}
	}
	abForgotten.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The index of a function's label in the call tree's labels, added if it
// isn't there.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmProfile::TreeLabel(const char* szLabel)
{
	uint32*		puiLabel;
	uint32		uiLabel;

	puiLabel = mcTreeLabels.Get(szLabel);
	if (puiLabel)
	{
		return *puiLabel;
	}
	uiLabel = (uint32)maszTreeLabels.NumElements();
	maszTreeLabels.Add(szLabel);
	mcTreeLabels.Put(szLabel, &uiLabel);
	return uiLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// The node for calls of the function (uiLabel, TreeLabel's) from
// uiParent's, added if there is none.  The last found is tried first, as a
// function's calls of another often come together.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmProfile::TreeChild(uint32 uiParent, uint32 uiLabel)
{
	SAsmCallTreeNode*	psParent;
	SAsmCallTreeNode*	psNode;
	int32				iChild;
	uint32				uiNode;

	psParent = masTree.Get(uiParent);
	if ((psParent->iLastFound >= 0) && (masTree.Get((size)psParent->iLastFound)->uiLabel == uiLabel))
	{
		return (uint32)psParent->iLastFound;
	}
	for (iChild = psParent->iFirstChild; iChild >= 0; iChild = psNode->iNext)
	{
		psNode = masTree.Get((size)iChild);
		if (psNode->uiLabel == uiLabel)
		{
			psParent->iLastFound = iChild;
			return (uint32)iChild;
		}
	}
	uiNode = (uint32)masTree.NumElements();
	psNode = masTree.Add();
	if (psNode == NULL)
	{
		//Its counts go to the parent rather than nowhere.
		gcLogger.Error2(__METHOD__, " Cannot add a node to the call tree.", NULL);
		return uiParent;
	}
	memset(psNode, 0, sizeof(SAsmCallTreeNode));
	psNode->uiLabel = uiLabel;
	psNode->iParent = (int32)uiParent;
	psNode->iFirstChild = -1;
	psNode->iLastFound = -1;
	psParent = masTree.Get(uiParent);
	psNode->iNext = psParent->iFirstChild;
	psParent->iFirstChild = (int32)uiNode;
	psParent->iLastFound = (int32)uiNode;
	return uiNode;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the node's children, and theirs, in label order: "tree depth
// calls cycles own label".  A node that counts nothing is left out, with
// those under it.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::WriteTree(CChars* psz, uint32 uiNode, uint32 uiDepth)
{
	CArrayChars				aszLabels;
	SAsmCallTreeNode*		psNode;
	int32					iChild;
	int32					iFound;
	size					ui;
	char					szNumbers[160];

	aszLabels.Init();
	for (iChild = masTree.Get(uiNode)->iFirstChild; iChild >= 0; iChild = psNode->iNext)
	{
		psNode = masTree.Get((size)iChild);
		if ((psNode->ulliCalls > 0) || (psNode->ulliCycles > 0) || (psNode->ulliOwnCycles > 0))
		{
			aszLabels.Add(maszTreeLabels.GetText(psNode->uiLabel));
		}
	}
	aszLabels.QuickSort(true);
	for (ui = 0; ui < aszLabels.NumElements(); ui++)
	{
		iFound = FindTreeChild(uiNode, aszLabels.GetText(ui));
		psNode = masTree.Get((size)iFound);
		snprintf(szNumbers, sizeof(szNumbers), "tree %u %llu %llu %llu ", (unsigned int)uiDepth, (unsigned long long)psNode->ulliCalls, (unsigned long long)psNode->ulliCycles, (unsigned long long)psNode->ulliOwnCycles);
		psz->Append(szNumbers);
		psz->Append(aszLabels.GetText(ui));
		psz->AppendNewLine();
		WriteTree(psz, (uint32)iFound, uiDepth + 1);
	}
	aszLabels.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the profiles in szFilename (as Write writes them) to these.  A
// function whose hash differs from the one here (other code) replaces it.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfile::Read(const char* szFilename)
{
	CTextFile				cFile;
	char*					szLine;
	char					szLabel[512];
	unsigned long long		ulliDirectPage;
	unsigned long long		ulliCalls;
	unsigned long long		ulliCycles;
	unsigned long long		ulliEntries;
	unsigned long long		ulliInstructions;
	unsigned long long		ulliRuntimeCycles;
	unsigned int			uiHash;
	long long				lliTime;
	unsigned int			uiLine;
	int						iRecursive;
	int						iFile;
	char*					szNext;
	CChars					szFile;
	CChars					szFunction;
	SAsmFunctionProfile*	psProfile;
	SAsmCallSiteProfile*	psCallSite;
	CChars					szKey;
	SAsmLineProfile*		psLine;
	SAsmCallTreeNode*		psNode;
	CArrayTemplate<uint32>	auiPath;
	unsigned long long		ulliOwnCycles;
	unsigned int			uiDepth;
	uint32					uiNode;

	cFile.Init();
	if (!cFile.Read(szFilename))
	{
		cFile.Kill();
		return false;
	}
	cFile.PassifyNewlines();
	szFunction.Init();
	auiPath.Init();
	uiNode = ASM_TREE_ROOT;
	auiPath.Add(&uiNode);
	for (szLine = cFile.Text(); szLine && *szLine; szLine = szNext)
	{
		//Each line ended where it ends before it is scanned: sscanf finds the length of all it is given
		//(MSVC's and glibc's both), and given the rest of the file each line read a 13 MB profile in minutes.
		szNext = strchr(szLine, '\n');
		if (szNext)
		{
			*szNext = '\0';
			szNext++;
		}
		if (sscanf(szLine, "cycles %llu", &ulliCycles) == 1)
		{
			mulliCycles += ulliCycles;
		}
		else if (sscanf(szLine, "function %511s %llu %llu %d %x %lld %llu", szLabel, &ulliDirectPage, &ulliCalls, &iRecursive, &uiHash, &lliTime, &ulliCycles) == 7)
		{
			psProfile = PutFunction(szLabel);
			if ((uiHash != 0) && (psProfile->uiHash != 0) && (psProfile->uiHash != uiHash))
			{
				Forget(psProfile, szLabel);
				psProfile = mcFunctions.Get(szLabel);
			}
			psProfile->ulliDirectPage += ulliDirectPage;
			psProfile->ulliCalls += ulliCalls;
			psProfile->bRecursive |= iRecursive != 0;
			psProfile->ulliCycles += ulliCycles;
			psProfile->uiHash = uiHash;
			psProfile->iTime = lliTime;
			szFunction.Kill();
			szFunction.Init(szLabel);
		}
		else if ((sscanf(szLine, "line %u %llu %llu %llu %llu %n", &uiLine, &ulliEntries, &ulliInstructions, &ulliCycles, &ulliRuntimeCycles, &iFile) == 5) && !szFunction.Empty())
		{
			szFile.Init(szLine + iFile);
			psLine = PutLine(szFunction.Text(), szFile.Text(), uiLine);
			psLine->ulliEntries += ulliEntries;
			psLine->ulliInstructions += ulliInstructions;
			psLine->ulliCycles += ulliCycles;
			psLine->ulliRuntimeCycles += ulliRuntimeCycles;
			szFile.Kill();
		}
		else if ((sscanf(szLine, "total %llu", &ulliCycles) == 1) && !szFunction.Empty())
		{
			psProfile = mcFunctions.Get(szFunction.Text());
			psProfile->ulliTotalCycles += ulliCycles;
		}
		else if (sscanf(szLine, "tree %u %llu %llu %llu %511s", &uiDepth, &ulliCalls, &ulliCycles, &ulliOwnCycles, szLabel) == 5)
		{
			//A node's parent is the last node read a level up (the root above level 0).
			if (uiDepth + 1 < auiPath.NumElements())
			{
				auiPath.RemoveRange(uiDepth + 1, auiPath.NumElements());
			}
			if (uiDepth + 1 == auiPath.NumElements())
			{
				uiNode = TreeChild(*auiPath.Tail(), TreeLabel(szLabel));
				psNode = masTree.Get(uiNode);
				psNode->ulliCalls += ulliCalls;
				psNode->ulliCycles += ulliCycles;
				psNode->ulliOwnCycles += ulliOwnCycles;
				auiPath.Add(&uiNode);
			}
		}
		else if (sscanf(szLine, "callsite %u %llu %llu %511s %n", &uiLine, &ulliCalls, &ulliCycles, szLabel, &iFile) == 4)
		{
			szFile.Init(szLine + iFile);
			LineKey(&szKey, szLabel, szFile.Text(), uiLine);
			psCallSite = mcCallSites.Get(szKey.Text());
			if (!psCallSite)
			{
				psCallSite = mcCallSites.Put(szKey.Text());
				memset(psCallSite, 0, sizeof(SAsmCallSiteProfile));
			}
			psCallSite->ulliCalls += ulliCalls;
			psCallSite->ulliCycles += ulliCycles;
			szKey.Kill();
			szFile.Kill();
		}
		else if (sscanf(szLine, "%511s %llu %llu %d", szLabel, &ulliDirectPage, &ulliCalls, &iRecursive) == 4)
		{
			//A profile from before line tables: "label directpage calls recursive".
			psProfile = PutFunction(szLabel);
			psProfile->ulliDirectPage += ulliDirectPage;
			psProfile->ulliCalls += ulliCalls;
			psProfile->bRecursive |= iRecursive != 0;
		}
	}
	auiPath.Kill();
	szFunction.Kill();
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// "cycles n", then for each function that ran "function label directpage
// calls recursive hash time cycles" (hash in hex, time in seconds since
// 1970, cycles its own code's and the runtime's it called) and its lines,
// "line number entries instructions cycles runtimecycles file", in label
// and line order.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfile::Write(const char* szFilename)
{
	CTextFile				cFile;
	CChars					sz;
	CArrayChars				aszLabels;
	CArrayChars				aszKeys;
	SMapIterator			sIterator;
	char*					szKey;
	SAsmFunctionProfile*	psProfile;
	SAsmCallSiteProfile*	psCallSite;
	SAsmLineProfile*		psLine;
	size					uiKeySize;
	size					uiDataSize;
	size					ui;
	size					uiKey;
	size					uiLabel;
	const char*				szTab;
	bool					bMore;
	char					szNumbers[160];
	bool					bResult;

	aszLabels.Init();
	for (bMore = mcFunctions.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize); bMore; bMore = mcFunctions.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize))
	{
		if ((psProfile->ulliCalls > 0) || (psProfile->ulliCycles > 0))
		{
			aszLabels.Add(szKey);
		}
	}
	aszLabels.QuickSort(true);
	aszKeys.Init();
	for (bMore = mcLines.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize); bMore; bMore = mcLines.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize))
	{
		aszKeys.Add(szKey);
	}
	aszKeys.QuickSort(true);

	sz.Init();
	snprintf(szNumbers, sizeof(szNumbers), "cycles %llu\n", (unsigned long long)mulliCycles);
	sz.Append(szNumbers);
	uiKey = 0;
	for (ui = 0; ui < aszLabels.NumElements(); ui++)
	{
		psProfile = mcFunctions.Get(aszLabels.GetText(ui));
		snprintf(szNumbers, sizeof(szNumbers), " %llu %llu %d %x %lld %llu\n", (unsigned long long)psProfile->ulliDirectPage, (unsigned long long)psProfile->ulliCalls, psProfile->bRecursive ? 1 : 0,
				 (unsigned int)psProfile->uiHash, (long long)psProfile->iTime, (unsigned long long)psProfile->ulliCycles);
		sz.Append("function ");
		sz.Append(aszLabels.GetText(ui));
		sz.Append(szNumbers);
		if (psProfile->ulliTotalCycles > 0)
		{
			snprintf(szNumbers, sizeof(szNumbers), "total %llu\n", (unsigned long long)psProfile->ulliTotalCycles);
			sz.Append(szNumbers);
		}

		//Its lines are the keys that start with its label and a tab.
		uiLabel = aszLabels.Get(ui)->Length();
		for (uiKey = 0; uiKey < aszKeys.NumElements(); uiKey++)
		{
			szKey = aszKeys.GetText(uiKey);
			if ((strncmp(szKey, aszLabels.GetText(ui), uiLabel) != 0) || (szKey[uiLabel] != '\t'))
			{
				continue;
			}
			psLine = mcLines.Get(szKey);
			szTab = strchr(szKey + uiLabel + 1, '\t');
			snprintf(szNumbers, sizeof(szNumbers), "line %d %llu %llu %llu %llu ", atoi(szKey + uiLabel + 1), (unsigned long long)psLine->ulliEntries, (unsigned long long)psLine->ulliInstructions, (unsigned long long)psLine->ulliCycles, (unsigned long long)psLine->ulliRuntimeCycles);
			sz.Append(szNumbers);
			sz.Append(szTab ? szTab + 1 : "");
			sz.AppendNewLine();
		}
	}

	//The call sites: "callsite line calls cycles callee file".
	aszKeys.ReInit();
	for (bMore = mcCallSites.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psCallSite, &uiDataSize); bMore; bMore = mcCallSites.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psCallSite, &uiDataSize))
	{
		aszKeys.Add(szKey);
	}
	aszKeys.QuickSort(true);
	for (uiKey = 0; uiKey < aszKeys.NumElements(); uiKey++)
	{
		szKey = aszKeys.GetText(uiKey);
		psCallSite = mcCallSites.Get(szKey);
		szTab = strchr(szKey, '\t');
		if (!szTab || !strchr(szTab + 1, '\t'))
		{
			continue;
		}
		snprintf(szNumbers, sizeof(szNumbers), "callsite %d %llu %llu ", atoi(szTab + 1), (unsigned long long)psCallSite->ulliCalls, (unsigned long long)psCallSite->ulliCycles);
		sz.Append(szNumbers);
		sz.Append(szKey, (size)(szTab - szKey));
		sz.Append(' ');
		sz.Append(strchr(szTab + 1, '\t') + 1);
		sz.AppendNewLine();
	}

	//The call tree: "tree depth calls cycles own label", each node before its children.
	WriteTree(&sz, ASM_TREE_ROOT, 0);
	cFile.Init(sz.Text());
	bResult = cFile.Write(szFilename);
	cFile.Kill();
	sz.Kill();
	aszKeys.Kill();
	aszLabels.Kill();
	return bResult;
}


//A source line's run in all the functions its code is in, for WriteReport.
struct SAsmProfileReportLine
{
	CChars	szFile;
	uint32	uiLine;
	uint64	ulliEntries;
	uint64	ulliCycles;
	uint64	ulliRuntimeCycles;
	CChars	szFunction;		//The function its code ran the most cycles in.
	uint64	ulliFunctionCycles;
};


//////////////////////////////////////////////////////////////////////////
//
// The most cycles first.
//
//////////////////////////////////////////////////////////////////////////
static int AsmCompareProfileReportLines(const void* pv1, const void* pv2)
{
	SAsmProfileReportLine*		ps1;
	SAsmProfileReportLine*		ps2;

	ps1 = *(SAsmProfileReportLine**)pv1;
	ps2 = *(SAsmProfileReportLine**)pv2;
	if (ps1->ulliCycles + ps1->ulliRuntimeCycles != ps2->ulliCycles + ps2->ulliRuntimeCycles)
	{
		return (ps1->ulliCycles + ps1->ulliRuntimeCycles > ps2->ulliCycles + ps2->ulliRuntimeCycles) ? -1 : 1;
	}
	return 0;
}


//A function's cycles, for WriteReport.
struct SAsmProfileReportFunction
{
	const char*				szLabel;
	SAsmFunctionProfile*	psProfile;
};


struct SAsmProfileReportCallSite
{
	const char*					szKey;		//"callee\tline\tfile".
	SAsmCallSiteProfile*	psCallSite;
};


//////////////////////////////////////////////////////////////////////////
//
// The most cycles first.
//
//////////////////////////////////////////////////////////////////////////
static int AsmCompareProfileReportCallSites(const void* pv1, const void* pv2)
{
	SAsmProfileReportCallSite*		ps1;
	SAsmProfileReportCallSite*		ps2;

	ps1 = (SAsmProfileReportCallSite*)pv1;
	ps2 = (SAsmProfileReportCallSite*)pv2;
	if (ps1->psCallSite->ulliCycles != ps2->psCallSite->ulliCycles)
	{
		return (ps1->psCallSite->ulliCycles > ps2->psCallSite->ulliCycles) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The most cycles first.
//
//////////////////////////////////////////////////////////////////////////
static int AsmCompareProfileReportFunctions(const void* pv1, const void* pv2)
{
	SAsmProfileReportFunction*		ps1;
	SAsmProfileReportFunction*		ps2;

	ps1 = (SAsmProfileReportFunction*)pv1;
	ps2 = (SAsmProfileReportFunction*)pv2;
	if (ps1->psProfile->ulliCycles != ps2->psProfile->ulliCycles)
	{
		return (ps1->psProfile->ulliCycles > ps2->psProfile->ulliCycles) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The text of line uiLine (1 based) of the file, without its indent, or
// empty if the file can't be read.  Files read are kept in pcFiles.
//
//////////////////////////////////////////////////////////////////////////
static void AsmProfileSourceText(CMapStringTemplate<CChars>* pcFiles, const char* szFile, uint32 uiLine, CChars* pszText)
{
	CChars*		pszContents;
	CTextFile	cFile;
	const char*	sz;
	uint32		ui;

	pszContents = pcFiles->Get(szFile);
	if (!pszContents)
	{
		pszContents = pcFiles->Put(szFile);
		cFile.Init();
		if (cFile.Read(szFile))
		{
			cFile.PassifyNewlines();
			pszContents->Init(cFile.Text());
		}
		else
		{
			pszContents->Init();
		}
		cFile.Kill();
	}
	sz = pszContents->Text();
	for (ui = 1; (ui < uiLine) && sz && *sz; ui++)
	{
		sz = strchr(sz, '\n');
		sz = sz ? sz + 1 : NULL;
	}
	if (!sz)
	{
		return;
	}
	while ((*sz == ' ') || (*sz == '\t'))
	{
		sz++;
	}
	for (; (*sz != '\0') && (*sz != '\n'); sz++)
	{
		pszText->Append(*sz);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A report of where the cycles went: the uiMost source lines that ran the
// most cycles (in all the functions their code is in: inlined code is a
// line of its callee), each with its share of the run, the times its code
// was entered, the function it ran the most in and its text, then the
// uiMost functions whose own code ran the most cycles.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfile::WriteReport(const char* szFilename, size uiMost)
{
	CMapStringTemplate<SAsmProfileReportLine>	cByLine;		//By "line\tfile".
	CMapStringTemplate<CChars>				cFiles;
	CArrayTemplate<SAsmProfileReportLine*>			apsLines;
	CArrayTemplate<SAsmProfileReportFunction>	asFunctions;
	CArrayTemplate<SAsmProfileReportCallSite>	asCallSites;
	SAsmProfileReportCallSite*						psReportCallSite;
	SAsmCallSiteProfile*					psCallSite;
	SAsmProfileReportFunction*						psFunction;
	SAsmProfileReportLine*							psReport;
	SAsmLineProfile*						psLine;
	SAsmFunctionProfile*					psProfile;
	SMapIterator							sIterator;
	char*									szKey;
	const char*								szTab;
	CChars									szLineKey;
	CChars									sz;
	CChars*									psz;
	const char*								szName;
	CTextFile								cFile;
	size									uiKeySize;
	size									uiDataSize;
	size									uiLabel;
	size									ui;
	bool									bMore;
	char									szNumbers[160];
	bool									bResult;

	cByLine.Init();
	for (bMore = mcLines.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize); bMore; bMore = mcLines.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize))
	{
		szTab = strchr(szKey, '\t');
		if (!szTab)
		{
			continue;
		}
		uiLabel = (size)(szTab - szKey);
		szLineKey.Init(szTab + 1);
		psReport = cByLine.Get(szLineKey.Text());
		if (!psReport)
		{
			psReport = cByLine.Put(szLineKey.Text());
			memset(psReport, 0, sizeof(SAsmProfileReportLine));
			psReport->szFile.Init(strchr(szTab + 1, '\t') ? strchr(szTab + 1, '\t') + 1 : "");
			psReport->uiLine = (uint32)atoi(szTab + 1);
			psReport->szFunction.Init();
		}
		psReport->ulliEntries += psLine->ulliEntries;
		psReport->ulliCycles += psLine->ulliCycles;
		psReport->ulliRuntimeCycles += psLine->ulliRuntimeCycles;
		if (psLine->ulliCycles > psReport->ulliFunctionCycles)
		{
			psReport->ulliFunctionCycles = psLine->ulliCycles;
			psReport->szFunction.Kill();
			psReport->szFunction.Init();
			psReport->szFunction.Append(szKey, uiLabel);
		}
		szLineKey.Kill();
	}

	apsLines.Init();
	for (bMore = cByLine.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psReport, &uiDataSize); bMore; bMore = cByLine.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psReport, &uiDataSize))
	{
		apsLines.Add(&psReport);
	}
	apsLines.Sort(AsmCompareProfileReportLines);

	sz.Init();
	cFiles.Init();
	snprintf(szNumbers, sizeof(szNumbers), "%llu cycles\n\nLines (cycles with the runtime's it called, %% of all, its own code's, times entered, file(line) in function: text)\n", (unsigned long long)mulliCycles);
	sz.Append(szNumbers);
	for (ui = 0; (ui < apsLines.NumElements()) && (ui < uiMost); ui++)
	{
		psReport = *apsLines.Get(ui);
		snprintf(szNumbers, sizeof(szNumbers), "%12llu %5.2f%% %12llu %10llu  ", (unsigned long long)(psReport->ulliCycles + psReport->ulliRuntimeCycles), (mulliCycles > 0) ? (100.0 * (double)(psReport->ulliCycles + psReport->ulliRuntimeCycles) / (double)mulliCycles) : 0.0, (unsigned long long)psReport->ulliCycles, (unsigned long long)psReport->ulliEntries);
		sz.Append(szNumbers);
		szName = strrchr(psReport->szFile.Text(), '/');
		szName = szName ? szName : strrchr(psReport->szFile.Text(), '\\');
		sz.Append(szName ? szName + 1 : psReport->szFile.Text());
		sz.Append('(');
		sz.Append((int64)psReport->uiLine);
		sz.Append(") in ");
		sz.Append(psReport->szFunction);
		sz.Append(": ");
		AsmProfileSourceText(&cFiles, psReport->szFile.Text(), psReport->uiLine, &sz);
		sz.AppendNewLine();
	}

	asFunctions.Init();
	for (bMore = mcFunctions.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize); bMore; bMore = mcFunctions.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize))
	{
		if (psProfile->ulliCycles > 0)
		{
			psFunction = asFunctions.Add();
			psFunction->szLabel = szKey;
			psFunction->psProfile = psProfile;
		}
	}
	asFunctions.Sort(AsmCompareProfileReportFunctions);
	sz.Append("\nFunctions (cycles of its own code and the runtime's it called, % of all, calls, function)\n");
	for (ui = 0; (ui < asFunctions.NumElements()) && (ui < uiMost); ui++)
	{
		psFunction = asFunctions.Get(ui);
		snprintf(szNumbers, sizeof(szNumbers), "%12llu %5.2f%% %10llu  ", (unsigned long long)psFunction->psProfile->ulliCycles, (mulliCycles > 0) ? (100.0 * (double)psFunction->psProfile->ulliCycles / (double)mulliCycles) : 0.0, (unsigned long long)psFunction->psProfile->ulliCalls);
		sz.Append(szNumbers);
		sz.Append(psFunction->szLabel);
		sz.AppendNewLine();
	}

	asCallSites.Init();
	for (bMore = mcCallSites.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psCallSite, &uiDataSize); bMore; bMore = mcCallSites.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psCallSite, &uiDataSize))
	{
		psReportCallSite = asCallSites.Add();
		psReportCallSite->szKey = szKey;
		psReportCallSite->psCallSite = psCallSite;
	}
	asCallSites.Sort(AsmCompareProfileReportCallSites);
	sz.Append("\nCall sites (cycles inside the calls, with all they called, % of all, calls, callee <- file(line): text)\n");
	for (ui = 0; (ui < asCallSites.NumElements()) && (ui < uiMost); ui++)
	{
		psReportCallSite = asCallSites.Get(ui);
		szTab = strchr(psReportCallSite->szKey, '\t');
		if (!szTab || !strchr(szTab + 1, '\t'))
		{
			continue;
		}
		snprintf(szNumbers, sizeof(szNumbers), "%12llu %5.2f%% %10llu  ", (unsigned long long)psReportCallSite->psCallSite->ulliCycles, (mulliCycles > 0) ? (100.0 * (double)psReportCallSite->psCallSite->ulliCycles / (double)mulliCycles) : 0.0, (unsigned long long)psReportCallSite->psCallSite->ulliCalls);
		sz.Append(szNumbers);
		sz.Append(psReportCallSite->szKey, (size)(szTab - psReportCallSite->szKey));
		sz.Append(" <- ");
		szName = strrchr(strchr(szTab + 1, '\t') + 1, '/');
		szName = szName ? szName : strrchr(strchr(szTab + 1, '\t') + 1, '\\');
		sz.Append(szName ? szName + 1 : strchr(szTab + 1, '\t') + 1);
		sz.Append('(');
		sz.Append((int64)atoi(szTab + 1));
		sz.Append("): ");
		AsmProfileSourceText(&cFiles, strchr(szTab + 1, '\t') + 1, (uint32)atoi(szTab + 1), &sz);
		sz.AppendNewLine();
	}
	asCallSites.Kill();

	cFile.Init(sz.Text());
	bResult = cFile.Write(szFilename);
	cFile.Kill();
	sz.Kill();
	asFunctions.Kill();
	apsLines.Kill();
	for (bMore = cFiles.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psz, &uiDataSize); bMore; bMore = cFiles.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psz, &uiDataSize))
	{
		psz->Kill();
	}
	cFiles.Kill();
	for (bMore = cByLine.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psReport, &uiDataSize); bMore; bMore = cByLine.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psReport, &uiDataSize))
	{
		psReport->szFile.Kill();
		psReport->szFunction.Kill();
	}
	cByLine.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAsmFunctionProfile* CAsmProfile::Get(const char* szLabel)
{
	return mcFunctions.Get(szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CAsmProfile::NumCycles(void) const
{
	return mulliCycles;
}


//////////////////////////////////////////////////////////////////////////
//
// The call tree's nodes, the root (ASM_TREE_ROOT) first.
//
//////////////////////////////////////////////////////////////////////////
size CAsmProfile::NumTreeNodes(void)
{
	return masTree.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAsmCallTreeNode* CAsmProfile::GetTreeNode(uint32 uiNode)
{
	return masTree.Get(uiNode);
}


//////////////////////////////////////////////////////////////////////////
//
// A tree node's function's label ("" for the root's).
//
//////////////////////////////////////////////////////////////////////////
const char* CAsmProfile::GetTreeLabel(uint32 uiLabel)
{
	return (uiLabel == ASM_TREE_NO_LABEL) ? "" : maszTreeLabels.GetText(uiLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// The node for calls of szLabel from uiParent's, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CAsmProfile::FindTreeChild(uint32 uiParent, const char* szLabel)
{
	SAsmCallTreeNode*	psNode;
	uint32*				puiLabel;
	int32				iChild;

	puiLabel = mcTreeLabels.Get(szLabel);
	if (!puiLabel)
	{
		return -1;
	}
	for (iChild = masTree.Get(uiParent)->iFirstChild; iChild >= 0; iChild = psNode->iNext)
	{
		psNode = masTree.Get((size)iChild);
		if (psNode->uiLabel == *puiLabel)
		{
			return iChild;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The node at the end of a path of labels from the root, each separated
// by a space ("_start _main _F__Fv"), or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CAsmProfile::FindTreePath(const char* szPath)
{
	CChars		szLabel;
	const char*	szStart;
	const char*	szEnd;
	int32		iNode;

	iNode = ASM_TREE_ROOT;
	for (szStart = szPath; (iNode >= 0) && *szStart; szStart = *szEnd ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szStart, ' ');
		szEnd = szEnd ? szEnd : szStart + strlen(szStart);
		szLabel.Init();
		szLabel.Append(szStart, (size)(szEnd - szStart));
		iNode = FindTreeChild((uint32)iNode, szLabel.Text());
		szLabel.Kill();
	}
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The labels of the functions that were called or ran a cycle, in order,
// as Write writes them.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::GetLabels(CArrayChars* paszDest)
{
	SMapIterator			sIterator;
	char*					szKey;
	SAsmFunctionProfile*	psProfile;
	size					uiKeySize;
	size					uiDataSize;
	bool					bMore;

	for (bMore = mcFunctions.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize); bMore; bMore = mcFunctions.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psProfile, &uiDataSize))
	{
		if ((psProfile->ulliCalls > 0) || (psProfile->ulliCycles > 0))
		{
			paszDest->Add(szKey);
		}
	}
	paszDest->QuickSort(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Every line's key, "label\tline\tfile" (LineKey), in order.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfile::GetLineKeys(CArrayChars* paszDest)
{
	SMapIterator		sIterator;
	char*				szKey;
	SAsmLineProfile*	psLine;
	size				uiKeySize;
	size				uiDataSize;
	bool				bMore;

	for (bMore = mcLines.StartIteration(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize); bMore; bMore = mcLines.Iterate(&sIterator, (void**)&szKey, &uiKeySize, (void**)&psLine, &uiDataSize))
	{
		paszDest->Add(szKey);
	}
	paszDest->QuickSort(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The line of its key (GetLineKeys), NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
SAsmLineProfile* CAsmProfile::GetLine(const char* szKey)
{
	return mcLines.Get(szKey);
}
