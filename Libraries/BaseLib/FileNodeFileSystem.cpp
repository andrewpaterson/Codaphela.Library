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
#include "FileUtil.h"
#include "FileNodeFileSystem.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileNodeSystemFile::Init(void)
{
	mszFullPath._Init();
	miExtensionIndex = ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileNodeSystemFile::Kill(void)
{
	mszFullPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFileNodeSystemFile::GetFullName(void) const
{
	return mszFullPath.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileNodeSystemFile::SetFullName(char* szFullName)
{
	CFileUtil	cFileUtil;

	miExtensionIndex = cFileUtil.FindExtension(szFullName);
	mszFullPath.Init(szFullName);
	return !mszFullPath.Empty() || StrEmpty(szFullName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFileNodeSystemFile::GetExtension(void) const
{
	if (miExtensionIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return "";
	}
	return mszFullPath.Text(miExtensionIndex + 1);
}

