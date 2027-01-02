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
#include "NameValues.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNameValues::Init(void)
{
	mauiBytes.Init();
	muiNames = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNameValues::Kill(void)
{
	mauiBytes.Kill();
	muiNames = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNameValues::ReInit(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds szName after the others, whether or not it is there already.
//
//////////////////////////////////////////////////////////////////////////
void CNameValues::Add(const char* szName, uint64 ulliValue)
{
	size	uiLength;
	uint8*	pui;

	uiLength = strlen(szName) + 1;
	pui = mauiBytes.InsertNumAt(sizeof(uint64) + uiLength, mauiBytes.NumElements());
	memcpy(pui, &ulliValue, sizeof(uint64));
	memcpy(pui + sizeof(uint64), szName, uiLength);
	muiNames++;
}


//////////////////////////////////////////////////////////////////////////
//
// The name after the one *puiPosition was left at (0 for the first), and
// its number; NULL after the last.
//
//////////////////////////////////////////////////////////////////////////
const char* CNameValues::Next(size* puiPosition, uint64* pulliValue)
{
	uint8*		pui;
	const char*	szName;

	if (*puiPosition >= mauiBytes.NumElements())
	{
		return NULL;
	}
	pui = mauiBytes.Get(*puiPosition);
	if (pulliValue)
	{
		memcpy(pulliValue, pui, sizeof(uint64));
	}
	szName = (const char*)pui + sizeof(uint64);
	*puiPosition += sizeof(uint64) + strlen(szName) + 1;
	return szName;
}


size CNameValues::NumNames(void) const { return muiNames; }


//////////////////////////////////////////////////////////////////////////
//
// The same names and numbers, in the same order.
//
//////////////////////////////////////////////////////////////////////////
bool CNameValues::Equals(CNameValues* pcOther)
{
	size	uiBytes;

	uiBytes = mauiBytes.NumElements();
	return (uiBytes == pcOther->mauiBytes.NumElements()) && ((uiBytes == 0) || (memcmp(mauiBytes.GetData(), pcOther->mauiBytes.GetData(), uiBytes) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNameValues::Write(CFileWriter* pcFile)
{
	return pcFile->WriteInt32((uint32)muiNames) && pcFile->WriteInt32((uint32)mauiBytes.NumElements()) &&
		((mauiBytes.NumElements() == 0) || pcFile->WriteData(mauiBytes.GetData(), mauiBytes.NumElements()));
}


//////////////////////////////////////////////////////////////////////////
//
// In place of the names there.  The bytes are as Write wrote them: whoever
// reads the file has checked it is whole.
//
//////////////////////////////////////////////////////////////////////////
bool CNameValues::Read(CFileReader* pcFile)
{
	uint32	uiNames;
	uint32	uiBytes;

	ReInit();
	if (!pcFile->ReadInt32(&uiNames) || !pcFile->ReadInt32(&uiBytes))
	{
		return false;
	}
	muiNames = uiNames;
	if (uiBytes == 0)
	{
		return true;
	}
	mauiBytes.Resize(uiBytes);
	return pcFile->ReadData(mauiBytes.GetData(), uiBytes);
}
