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
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/ChunkFile.h"
#include "AsmChunks.h"
#include "AsmLineTable.h"


//////////////////////////////////////////////////////////////////////////
//
// Lines by address; at one address the one added last (a later .line at
// the same place) last.
//
//////////////////////////////////////////////////////////////////////////
static int CompareAsmLines(const void* pvLeft, const void* pvRight)
{
	const SAsmLineEntry*	psLeft;
	const SAsmLineEntry*	psRight;

	psLeft = (const SAsmLineEntry*)pvLeft;
	psRight = (const SAsmLineEntry*)pvRight;
	if (psLeft->uiAddress != psRight->uiAddress)
	{
		return (psLeft->uiAddress < psRight->uiAddress) ? -1 : 1;
	}
	return (psLeft->uiOrder < psRight->uiOrder) ? -1 : ((psLeft->uiOrder > psRight->uiOrder) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::Init(void)
{
	maszFiles.Init();
	mcFileIndices.Init();
	masLines.Init();
	masFingerprints.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masFingerprints.NumElements(); ui++)
	{
		masFingerprints.Get(ui)->szLabel.Kill();
	}
	masFingerprints.Kill();
	masLines.Kill();
	mcFileIndices.Kill();
	maszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::Clear(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The code at uiAddress is for line uiLine (1 based; 0 for none) of szFile.
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::AddLine(uint32 uiAddress, const char* szFile, uint32 uiLine)
{
	SAsmLineEntry*		psLine;

	psLine = masLines.Add();
	psLine->uiAddress = uiAddress;
	psLine->uiFile = FileIndex(szFile);
	psLine->uiLine = uiLine;
	psLine->uiOrder = (uint32)(masLines.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// szFile's index in the files, added if it isn't one yet.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmLineTable::FileIndex(const char* szFile)
{
	uint32*	puiFile;
	uint32	uiFile;

	puiFile = mcFileIndices.Get(szFile);
	if (puiFile)
	{
		return *puiFile;
	}
	uiFile = (uint32)maszFiles.NumElements();
	maszFiles.Add(szFile);
	mcFileIndices.Put(szFile, &uiFile);
	return uiFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::AddFingerprint(const char* szLabel, uint32 uiHash, int64 iTime)
{
	SAsmLineFingerprint*	psFingerprint;

	psFingerprint = masFingerprints.Add();
	psFingerprint->szLabel.Init(szLabel);
	psFingerprint->uiHash = uiHash;
	psFingerprint->iTime = iTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::Sort(void)
{
	masLines.Sort(CompareAsmLines);
}


//////////////////////////////////////////////////////////////////////////
//
// Every line's address moved by iOffset: a module's table from its link's
// addresses to its own (or to where it was loaded).
//
//////////////////////////////////////////////////////////////////////////
void CAsmLineTable::Move(int64 iOffset)
{
	size	i;

	for (i = 0; i < masLines.NumElements(); i++)
	{
		masLines.Get(i)->uiAddress = (uint32)(masLines.Get(i)->uiAddress + iOffset);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAsmLineTable::NumLines(void) const
{
	return masLines.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAsmLineEntry* CAsmLineTable::GetLine(size uiIndex)
{
	return masLines.SafeGet(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The line the code at uiAddress is for: the last at or before it (after
// Sort).  NULL if there is none, or it is for no line.
//
//////////////////////////////////////////////////////////////////////////
SAsmLineEntry* CAsmLineTable::FindLine(uint32 uiAddress)
{
	size				uiLow;
	size				uiHigh;
	size				uiMiddle;
	SAsmLineEntry*		psLine;

	uiLow = 0;
	uiHigh = masLines.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		if (masLines.Get(uiMiddle)->uiAddress <= uiAddress)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	if (uiLow == 0)
	{
		return NULL;
	}
	psLine = masLines.Get(uiLow - 1);
	return (psLine->uiLine != 0) ? psLine : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAsmLineTable::NumFiles(void) const
{
	return maszFiles.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CAsmLineTable::GetFile(size uiIndex)
{
	return (uiIndex < maszFiles.NumElements()) ? maszFiles.Get(uiIndex)->Text() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAsmLineTable::NumFingerprints(void) const
{
	return masFingerprints.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two paths name the same file: letters in either case, and '/'
// and '\' the same.
//
//////////////////////////////////////////////////////////////////////////
static bool AsmSamePath(const char* szLeft, const char* szRight)
{
	char	cLeft;
	char	cRight;

	for (;; szLeft++, szRight++)
	{
		cLeft = (*szLeft == '\\') ? '/' : ToLower(*szLeft);
		cRight = (*szRight == '\\') ? '/' : ToLower(*szRight);
		if (cLeft != cRight)
		{
			return false;
		}
		if (cLeft == '\0')
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the file szFile names (AsmSamePath).
//
//////////////////////////////////////////////////////////////////////////
bool CAsmLineTable::FindFile(const char* szFile, uint32* puiFile)
{
	size	ui;

	for (ui = 0; ui < maszFiles.NumElements(); ui++)
	{
		if (AsmSamePath(maszFiles.GetText(ui), szFile))
		{
			*puiFile = (uint32)ui;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the code for line uiLine of szFile starts, each place, added to
// pauiAddresses in address order: a line can have code in more than one
// place (a loop's test, a function inlined).  A line with no code is
// taken as the next line of the file that has some, as a debugger moves
// a breakpoint to it.  Returns the line found, 0 if there is none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmLineTable::FindLineAddresses(const char* szFile, uint32 uiLine, CArrayUint32* pauiAddresses)
{
	uint32				uiFile;
	uint32				uiFound;
	size				ui;
	SAsmLineEntry*		psLine;

	if (!FindFile(szFile, &uiFile))
	{
		return 0;
	}
	uiFound = 0;
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		psLine = masLines.Get(ui);
		if ((psLine->uiFile == uiFile) && (psLine->uiLine >= uiLine) && ((uiFound == 0) || (psLine->uiLine < uiFound)))
		{
			uiFound = psLine->uiLine;
		}
	}
	if (uiFound == 0)
	{
		return 0;
	}
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		psLine = masLines.Get(ui);
		if ((psLine->uiFile == uiFile) && (psLine->uiLine == uiFound))
		{
			pauiAddresses->Add(psLine->uiAddress);
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The code of the line the code at uiAddress is for, in every place it
// is: each from where it starts up to where the next line's starts, added
// to pauiRanges as a start and an end (exclusive), for a debugger to step
// the line.  False if the address has no line.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmLineTable::FindLineRanges(uint32 uiAddress, CArrayUint32* pauiRanges)
{
	SAsmLineEntry*		psFound;
	SAsmLineEntry*		psLine;
	size				ui;
	size				uiNext;

	psFound = FindLine(uiAddress);
	if (psFound == NULL)
	{
		return false;
	}
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		psLine = masLines.Get(ui);
		if ((psLine->uiFile != psFound->uiFile) || (psLine->uiLine != psFound->uiLine))
		{
			continue;
		}

		//Of lines at one address the last is the one there.
		for (uiNext = ui + 1; (uiNext < masLines.NumElements()) && (masLines.Get(uiNext)->uiAddress == psLine->uiAddress); uiNext++)
		{
		}
		if (uiNext != ui + 1)
		{
			psLine = masLines.Get(uiNext - 1);
			if ((psLine->uiFile != psFound->uiFile) || (psLine->uiLine != psFound->uiLine))
			{
				continue;
			}
		}
		pauiRanges->Add(psLine->uiAddress);
		pauiRanges->Add((uiNext < masLines.NumElements()) ? masLines.Get(uiNext)->uiAddress : 0xFFFFFFFF);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the next line's code starts after uiAddress (a function's first
// line, after its entry code that has none).  False if no line is after
// it.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmLineTable::FindNextLine(uint32 uiAddress, uint32* puiNext)
{
	size				uiLow;
	size				uiHigh;
	size				uiMiddle;
	SAsmLineEntry*		psLine;

	uiLow = 0;
	uiHigh = masLines.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		if (masLines.Get(uiMiddle)->uiAddress <= uiAddress)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	for (; uiLow < masLines.NumElements(); uiLow++)
	{
		psLine = masLines.Get(uiLow);
		if (psLine->uiLine != 0)
		{
			*puiNext = psLine->uiAddress;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAsmLineFingerprint* CAsmLineTable::GetFingerprint(size uiIndex)
{
	return masFingerprints.SafeGet(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAsmLineFingerprint* CAsmLineTable::FindFingerprint(const char* szLabel)
{
	size	ui;

	for (ui = 0; ui < masFingerprints.NumElements(); ui++)
	{
		if (masFingerprints.Get(ui)->szLabel.Equals(szLabel))
		{
			return masFingerprints.Get(ui);
		}
	}
	return NULL;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAsmLineTable::WriteChunks(CChunkFile* pcChunkFile)
{
	size					ui;
	SAsmLineEntry*			psLine;
	SAsmLineFingerprint*	psFingerprint;
	bool					bResult;

	bResult = pcChunkFile->WriteChunkBegin();
	bResult &= AsmWriteMagic(pcChunkFile, ASM_LINE_TABLE_MAGIC, ASM_LINE_TABLE_VERSION);
	bResult &= pcChunkFile->WriteChunkEnd("Header");

	bResult &= pcChunkFile->WriteChunkBegin();
	bResult &= pcChunkFile->WriteInt32((uint32)maszFiles.NumElements());
	for (ui = 0; ui < maszFiles.NumElements(); ui++)
	{
		bResult &= AsmWriteText(pcChunkFile, maszFiles.GetText(ui));
	}
	bResult &= pcChunkFile->WriteChunkEnd("Files");

	bResult &= pcChunkFile->WriteChunkBegin();
	bResult &= pcChunkFile->WriteInt32((uint32)masLines.NumElements());
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		psLine = masLines.Get(ui);
		bResult &= pcChunkFile->WriteInt32(psLine->uiAddress);
		bResult &= pcChunkFile->WriteInt32(psLine->uiFile);
		bResult &= pcChunkFile->WriteInt32(psLine->uiLine);
		bResult &= pcChunkFile->WriteInt32(psLine->uiOrder);
	}
	bResult &= pcChunkFile->WriteChunkEnd("Lines");

	bResult &= pcChunkFile->WriteChunkBegin();
	bResult &= pcChunkFile->WriteInt32((uint32)masFingerprints.NumElements());
	for (ui = 0; ui < masFingerprints.NumElements(); ui++)
	{
		psFingerprint = masFingerprints.Get(ui);
		bResult &= psFingerprint->szLabel.WriteString(pcChunkFile);
		bResult &= pcChunkFile->WriteInt32(psFingerprint->uiHash);
		bResult &= pcChunkFile->WriteInt64(psFingerprint->iTime);
	}
	bResult &= pcChunkFile->WriteChunkEnd("Fingerprints");
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAsmLineTable::ReadChunks(CChunkFile* pcChunkFile)
{
	uint32					uiCount;
	uint32					ui;
	SAsmLineEntry*			psLine;
	SAsmLineFingerprint*	psFingerprint;
	CChars					sz;
	bool					bRead;

	if (!pcChunkFile->ReadChunkBegin("Header") || !AsmReadMagic(pcChunkFile, ASM_LINE_TABLE_MAGIC, ASM_LINE_TABLE_VERSION) || !pcChunkFile->ReadChunkEnd())
	{
		return false;
	}

	if (!pcChunkFile->ReadChunkBegin("Files") || !pcChunkFile->ReadInt32(&uiCount))
	{
		return false;
	}
	for (ui = 0; ui < uiCount; ui++)
	{
		sz.Init();
		bRead = AsmReadText(pcChunkFile, &sz);
		if (bRead)
		{
			FileIndex(sz.Text());
		}
		sz.Kill();
		if (!bRead)
		{
			return false;
		}
	}
	if (!pcChunkFile->ReadChunkEnd())
	{
		return false;
	}

	if (!pcChunkFile->ReadChunkBegin("Lines") || !pcChunkFile->ReadInt32(&uiCount))
	{
		return false;
	}
	for (ui = 0; ui < uiCount; ui++)
	{
		psLine = masLines.Add();
		if (!pcChunkFile->ReadInt32(&psLine->uiAddress) || !pcChunkFile->ReadInt32(&psLine->uiFile) ||
			!pcChunkFile->ReadInt32(&psLine->uiLine) || !pcChunkFile->ReadInt32(&psLine->uiOrder))
		{
			return false;
		}
		if (psLine->uiFile >= maszFiles.NumElements())
		{
			return false;
		}
	}
	if (!pcChunkFile->ReadChunkEnd())
	{
		return false;
	}

	if (!pcChunkFile->ReadChunkBegin("Fingerprints") || !pcChunkFile->ReadInt32(&uiCount))
	{
		return false;
	}
	for (ui = 0; ui < uiCount; ui++)
	{
		psFingerprint = masFingerprints.Add();
		psFingerprint->szLabel.Init();
		if (!AsmReadText(pcChunkFile, &psFingerprint->szLabel) || !pcChunkFile->ReadInt32(&psFingerprint->uiHash) ||
			!pcChunkFile->ReadInt64(&psFingerprint->iTime))
		{
			return false;
		}
	}
	return pcChunkFile->ReadChunkEnd();
}
