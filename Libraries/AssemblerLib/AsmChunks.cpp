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
#include "AsmChunks.h"


//////////////////////////////////////////////////////////////////////////
//
// Writes a string the way CChars::WriteString does (for AsmReadText).
//
//////////////////////////////////////////////////////////////////////////
bool AsmWriteText(CFileWriter* pcWriter, const char* szText)
{
	CChars	szWrite;
	bool	bResult;

	szWrite.Init(szText);
	bResult = szWrite.WriteString(pcWriter);
	szWrite.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a string written by CChars::WriteString into an initialised CChars.
//
//////////////////////////////////////////////////////////////////////////
bool AsmReadText(CFileReader* pcReader, CChars* psz)
{
	CChars	szRead;

	if (!szRead.ReadString(pcReader))
	{
		return false;
	}
	psz->Kill();
	psz->Init(szRead.Text());
	szRead.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool AsmWriteMagic(CFileWriter* pcWriter, const char* szMagic, int32 iVersion)
{
	return AsmWriteText(pcWriter, szMagic) && pcWriter->WriteInt32(iVersion);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool AsmReadMagic(CFileReader* pcReader, const char* szMagic, int32 iVersion)
{
	CChars	szRead;
	int32	iRead;
	bool	bResult;

	szRead.Init();
	bResult = AsmReadText(pcReader, &szRead) && szRead.Equals(szMagic);
	szRead.Kill();
	return bResult && pcReader->ReadInt32(&iRead) && (iRead == iVersion);
}
