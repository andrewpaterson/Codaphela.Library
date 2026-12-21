/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "ExternalObjectWriter.h"


//////////////////////////////////////////////////////////////////////////
//
// szBaseName's separators become '/', and a trailing one goes.
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectWriter::Init(const char* szDirectory, const char* szBaseName)
{
	mszDirectory.Init(szDirectory);
	mszObjectBaseName.Init(szBaseName);
	mszObjectBaseName.Replace("\\", "/");
	if (mszObjectBaseName.EndsWith("/"))
	{
		mszObjectBaseName.RemoveLastCharacter();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectWriter::Kill(void)
{
	mszObjectBaseName.Kill();
	mszDirectory.Kill();
	CUnknown::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectWriter::ObjectStartsWithBaseName(const char* szObjectName)
{
	CChars	szName;

	szName.Fake(szObjectName);
	return szName.StartsWith(mszObjectBaseName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// szObjectName after the base name and the '/' that follows it.
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectWriter::RemainingName(CChars* pszRemainingName, const char* szObjectName)
{
	pszRemainingName->Init(szObjectName);
	pszRemainingName->RemoveFromStart(mszObjectBaseName.Length());
	if (pszRemainingName->StartsWith("/"))
	{
		pszRemainingName->RemoveCharacter(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectWriter::Begin(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectWriter::End(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the writer's files hold a schema, written after their objects
// (WriteSchema).  A writer whose files can't, one object a file, writes
// none, and its files are read without a check.
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectWriter::HoldsSchema(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The file's schema, written after its objects: the classes of the
// objects written, with the program's schema name and versions.
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectWriter::WriteSchema(CObjectSchema* pcSchema)
{
	return gcLogger.Error2(__METHOD__, " This writer's files can't hold a schema.", NULL);
}

