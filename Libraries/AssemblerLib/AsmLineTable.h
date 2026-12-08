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
#ifndef __ASM_LINE_TABLE_H__
#define __ASM_LINE_TABLE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/AbstractFile.h"
#include "BaseLib/ChunkFile.h"


#define ASM_LINE_TABLE_MAGIC		"Asm65LineTable"
#define ASM_LINE_TABLE_VERSION		1


//Where the code for a line of a source file starts.  A line of 0 is code for no line (past the end of a section that
//has lines).
struct SAsmLineEntry
{
	uint32	uiAddress;
	uint32	uiFile;
	uint32	uiLine;
	uint32	uiOrder;		//When it was added (of lines at one address the last added is the one).
};


//A linked function's fingerprint (an object's .fingerprint): its code's hash and when it was compiled.
struct SAsmLineFingerprint
{
	CChars	szLabel;
	uint32	uiHash;
	int64	iTime;
};


typedef CArrayTemplate<SAsmLineEntry>			CArrayAsmLineEntries;
typedef CArrayTemplate<SAsmLineFingerprint>		CArrayAsmLineFingerprints;


//The linker's line table: from an address in the program to the source line its code is for (.line), and the
//linked functions' fingerprints.  Lines are in address order once Sort is called.  It is kept in the program's debug
//file, for a debugger.
//Design page: Docs/compiler/design/assemblerlib.md
class CAsmLineTable
{
protected:
	CArrayChars					maszFiles;
	CHashMapString<uint32, SArrayLargeSize>	mcFileIndices;
	CArrayAsmLineEntries		masLines;
	CArrayAsmLineFingerprints	masFingerprints;

public:
	void					Init(void);
	void					Kill(void);
	void					Clear(void);

	void					AddLine(uint32 uiAddress, const char* szFile, uint32 uiLine);
	void					AddFingerprint(const char* szLabel, uint32 uiHash, int64 iTime);
	void					Sort(void);
	void					Move(int64 iOffset);

	size					NumLines(void) const;
	SAsmLineEntry*			GetLine(size uiIndex);
	SAsmLineEntry*			FindLine(uint32 uiAddress);
	uint32					FindLineAddresses(const char* szFile, uint32 uiLine, CArrayUint32* pauiAddresses);
	bool					FindLineRanges(uint32 uiAddress, CArrayUint32* pauiRanges);
	bool					FindNextLine(uint32 uiAddress, uint32* puiNext);
	bool					FindFile(const char* szFile, uint32* puiFile);
	size					NumFiles(void) const;
	char*					GetFile(size uiIndex);
	size					NumFingerprints(void) const;
	SAsmLineFingerprint*	GetFingerprint(size uiIndex);
	SAsmLineFingerprint*	FindFingerprint(const char* szLabel);

	bool					WriteChunks(CChunkFile* pcChunkFile);
	bool					ReadChunks(CChunkFile* pcChunkFile);

protected:
	uint32					FileIndex(const char* szFile);
};


#endif // __ASM_LINE_TABLE_H__

