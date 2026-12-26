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
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/ChunkFileFileSystem.h"
#include "ObjectFileGeneral.h"
#include "SerialisedObject.h"
#include "ObjectSchema.h"
#include "ChunkFileObjectWriter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChunkFileObjectWriter::Init(const char* szDirectory, const char* szBaseName, const char* szChunkFilename)
{
	CExternalObjectWriter::Init(szDirectory, szBaseName);
	mszFilename.Init(szChunkFilename);
	mcChunkFile._Init();
	mcChunkFileFileSystem._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChunkFileObjectWriter::Kill(void)
{
	mszFilename.Kill();
	CExternalObjectWriter::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False if the file can't be made: then there is nothing to End.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectWriter::Begin(void)
{
	CDiskFile*	pcDiskFile;
	CFileUtil	cFileUtil;
	CChars		szFullDirectory;
	CChars		szFilename;

	CExternalObjectWriter::Begin();

	szFullDirectory.Init(mszDirectory);
	cFileUtil.AppendToPath(&szFullDirectory, mszObjectBaseName.Text());

	if (!cFileUtil.Exists(szFullDirectory.Text()))
	{
		if (!cFileUtil.TouchDir(szFullDirectory.Text()))
		{
			gcLogger.Error2(__METHOD__, " Could not create directory [", szFullDirectory.Text(), "].", NULL);
		}
	}
	szFilename.Init(szFullDirectory);
	szFullDirectory.Kill();

	cFileUtil.AppendToPath(&szFilename, mszFilename.Text());
	szFilename.Append(".");
	szFilename.Append(OBJECT_FILE_EXTENSION);

	pcDiskFile = DiskFile(szFilename.Text());
	szFilename.Kill();

	mcChunkFile.Init(pcDiskFile);
	mcChunkFileFileSystem.Init(&mcChunkFile);
	if (!mcChunkFileFileSystem.WriteOpen(CHUNKED_OBJECT_FILE))
	{
		mcChunkFileFileSystem.Kill();
		mcChunkFile.Kill();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectWriter::End(void)
{
	mcChunkFileFileSystem.WriteClose();
	mcChunkFileFileSystem.Kill();
	mcChunkFile.Kill();

	return CExternalObjectWriter::End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectWriter::Write(CSerialisedObject* pcSerialised)
{
	CChars	szChunkName;
	bool	bResult;
	char*	szName;

	if (pcSerialised->IsNamed())
	{
		szName = pcSerialised->GetName();
		bResult = ObjectStartsWithBaseName(szName);
		if (!bResult)
		{
			return false;
		}
		RemainingName(&szChunkName, szName);
	}
	else if (pcSerialised->IsIndexed())
	{
		Unnamed(pcSerialised, &szChunkName);
	}
	else
	{
		return false;
	}

	bResult = mcChunkFileFileSystem.WriteChunkBegin(szChunkName.Text());
	bResult = bResult && mcChunkFileFileSystem.WriteData(pcSerialised, pcSerialised->GetLength());
	bResult = bResult && mcChunkFileFileSystem.WriteChunkEnd();

	szChunkName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectWriter::HoldsSchema(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In a chunk of its own, OBJECT_SCHEMA_CHUNK.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectWriter::WriteSchema(CObjectSchema* pcSchema)
{
	bool	bResult;

	bResult = mcChunkFileFileSystem.WriteChunkBegin(OBJECT_SCHEMA_CHUNK);
	bResult = bResult && pcSchema->Write(&mcChunkFileFileSystem);
	bResult = bResult && mcChunkFileFileSystem.WriteChunkEnd();
	return bResult;
}

