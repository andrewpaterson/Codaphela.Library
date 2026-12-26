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
#include "BaseLib/Chars.h"
#include "MapHelper.h"
#include "MapIntString.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapIntString::Put(int iKey, const char* szValue)
{
	if (szValue == NULL)
	{
		return false;
	}

	return CMapBlock::Put(&iKey, sizeof(int), szValue, StrLen(szValue) + 1);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapIntString::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	return (CMapBlock::Read(pcFileReader, &CompareInt, this, NULL, sizeof(int), MAP_ANY_SIZE, pcMallocLife) && CheckTextValues()) || MallocLifeFailed(pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapIntString::Dump(void)
{
	SMapIterator	sIter;
	int*			piKey;
	char*			szValue;
	size			iKeySize;
	size			iValueSize;
	bool			bHasNext;
	CChars			sz;

	sz.Init();
	bHasNext = StartIteration(&sIter, (void**)&piKey, &iKeySize, (void**)&szValue, &iValueSize);
	while (bHasNext)
	{
		sz.Append("[");
		sz.Append(*piKey);
		sz.Append("] -> [");
		sz.Append(szValue);
		sz.Append("]");
		sz.AppendNewLine();
		bHasNext = Iterate(&sIter, (void**)&piKey, &iKeySize, (void**)&szValue, &iValueSize);
	}

	sz.DumpKill();
}

