/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __INTEL_HEX_H__
#define __INTEL_HEX_H__
#include "ArrayTemplate.h"
#include "ArrayUint8.h"
#include "Chars.h"


//A run of bytes at consecutive addresses.
struct SIntelHexSegment
{
	uint32				uiAddress;
	CArrayLargeUint8	cBytes;
};


typedef CArrayTemplate<SIntelHexSegment>	CArrayIntelHexSegments;


//The bytes of an Intel HEX file: data records (00), end of file (01), extended segment
//address (02) and extended linear address (04).  Start addresses (03 and 05) are ignored.
//The segments are in address order, joined where they touch; a byte given twice, a bad
//checksum, bad hex or a missing end record is an error.
//
//WriteFile writes one, of a memory's contents, for a ROM programmer or an emulator.
class CIntelHex
{
protected:
	CArrayIntelHexSegments	macSegments;
	CChars					mszError;

public:
	void				Init(void);
	void				Kill(void);

	bool				Read(const char* szFilename);
	bool				Parse(const char* szText);
	const char*			GetError(void) const;

	size				NumSegments(void) const;
	SIntelHexSegment*	GetSegment(size uiIndex);
	bool				IsEmpty(void) const;
	uint32				GetLowAddress(void);
	uint64				GetEndAddress(void);
	bool				Get(uint32 uiAddress, uint8* puiByte);
	void				Fill(uint32 uiAddress, uint32 uiLength, uint8 uiFill, uint8* puiDest);

	static bool			WriteFile(const char* szFilename, uint32 uiAddress, const uint8* puiBytes, uint32 uiLength, uint8 uiFill);

protected:
	void				Clear(void);
	bool				ParseRecord(const char* szLine, size uiLength, uint32 uiLine, uint32* puiBase, bool* pbEnd);
	void				Write(uint32 uiAddress, uint8* puiBytes, size uiLength);
	bool				Join(void);
	bool				Error(uint32 uiLine, const char* szMessage);

	static void			AppendRecord(CLargeChars* pszDest, uint8 uiType, uint32 uiAddress, const uint8* puiBytes, uint32 uiLength);
};


#endif // __INTEL_HEX_H__
