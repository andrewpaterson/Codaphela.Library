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
#include "BaseLib/ChunkFileFileSystem.h"
#include "ObjectFileGeneral.h"
#include "ChunkFileSystemObjectReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: Begin makes mcChunkFile and sets mbBegun, without which End leaves it alone.
void CChunkFileSystemObjectReader::Init(const char* szDirectory, const char* szChunkFilename)
{
	CChunkFileObjectReader::Init(&mcChunkFileFileSystem);
	mszFilename.Init(szChunkFilename);
	mszFullDirectory.Init(szDirectory);
	mbBegun = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChunkFileSystemObjectReader::Kill(void)
{
	mszFullDirectory.Kill();
	mszFilename.Kill();
	CChunkFileObjectReader::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileSystemObjectReader::Begin(void)
{
	CDiskFile*	pcDiskFile;
	CFileUtil	cFileUtil;
	CChars		szFilename;

	CExternalObjectReader::Begin();

	szFilename.Init(mszFullDirectory);

	cFileUtil.AppendToPath(&szFilename, mszFilename.Text());
	szFilename.Append(".");
	szFilename.Append(OBJECT_FILE_EXTENSION);

	pcDiskFile = DiskFile(szFilename.Text());
	szFilename.Kill();

	mcChunkFile.Init(pcDiskFile);
	mcChunkFileFileSystem.Init(&mcChunkFile);
	mbBegun = true;
	return mcChunkFileFileSystem.ReadOpen();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileSystemObjectReader::End(void)
{
	if (!mbBegun)
	{
		return false;
	}
	mbBegun = false;
	mcChunkFileFileSystem.ReadClose();
	mcChunkFileFileSystem.Kill();
	mcChunkFile.Kill();
	return true;
}

