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
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/ChunkFileFile.h"
#include "BaseLib/ChunkFileFileSystem.h"
#include "SerialisedObject.h"
#include "ObjectDescriptions.h"
#include "ObjectFileGeneral.h"
#include "ObjectIO.h"
#include "ChunkFileObjectReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChunkFileObjectReader::Init(CChunkFileFileSystem* pcChunkFile)
{
	mpcChunkFile = pcChunkFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChunkFileObjectReader::Kill(void)
{
	mpcChunkFile = NULL;
	CExternalObjectReader::Kill();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSerialisedObject* CChunkFileObjectReader::Read(OIndex oi)
{
	CChars				szUnnamed;
	CSerialisedObject*	pcSerialised;

	pcSerialised = Read(CObjectIO::Unnamed(oi, &szUnnamed));
	szUnnamed.Kill();
	return pcSerialised;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSerialisedObject* CChunkFileObjectReader::Read(const char* szChunkName)
{
	CSerialisedObject*	pcSerialised;
	CChunkFileFile		cChunkFile;
	CFileBasic			cFileBasic;

	if (!mpcChunkFile->ReadChunkBegin(szChunkName))
	{
		return NULL;
	}

	cChunkFile.Init(mpcChunkFile->GetChunkFile());
	cFileBasic.Init(&cChunkFile);
	cFileBasic.Open(EFM_Read);
	pcSerialised = ReadSerialised(&cFileBasic);
	cFileBasic.Close();
	cFileBasic.Kill();
	cChunkFile.Kill();

	//The chunk is ended whether or not it could be read.
	if (!mpcChunkFile->ReadChunkEnd())
	{
		gcSystemAllocator.Free(pcSerialised);
		pcSerialised = NULL;
	}
	return pcSerialised;
}


//////////////////////////////////////////////////////////////////////////
//
// From their chunk (CChunkFileObjectWriter::WriteDescriptions); false if
// the file has none, or they can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectReader::ReadDescriptions(CObjectDescriptions* pcDescriptions)
{
	CChunkFileFile	cChunkFile;
	CFileBasic		cFileBasic;
	bool			bResult;

	if (!mpcChunkFile->ReadChunkBegin(OBJECT_DESCRIPTIONS_CHUNK))
	{
		return false;
	}
	cChunkFile.Init(mpcChunkFile->GetChunkFile());
	cFileBasic.Init(&cChunkFile);
	cFileBasic.Open(EFM_Read);
	bResult = pcDescriptions->Read(&cFileBasic);
	cFileBasic.Close();
	cFileBasic.Kill();
	cChunkFile.Kill();
	return mpcChunkFile->ReadChunkEnd() && bResult;
}

