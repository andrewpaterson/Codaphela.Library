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
#include "ObjectSchema.h"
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

	if (!OpenChunk(szChunkName, &cChunkFile, &cFileBasic))
	{
		return NULL;
	}
	pcSerialised = ReadSerialised(&cFileBasic);

	//The chunk is ended whether or not it could be read.
	if (!CloseChunk(&cChunkFile, &cFileBasic))
	{
		gcSystemAllocator.Free(pcSerialised);
		pcSerialised = NULL;
	}
	return pcSerialised;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectReader::HoldsSchema(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// From its chunk (CChunkFileObjectWriter::WriteSchema); false if the
// file has none, or it can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectReader::ReadSchema(CObjectSchema* pcSchema)
{
	CChunkFileFile	cChunkFile;
	CFileBasic		cFileBasic;
	bool			bResult;

	if (!OpenChunk(OBJECT_SCHEMA_CHUNK, &cChunkFile, &cFileBasic))
	{
		return false;
	}
	bResult = pcSchema->Read(&cFileBasic);
	return CloseChunk(&cChunkFile, &cFileBasic) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The chunk named begun and open to be read as a file; false if the file
// has no such chunk.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectReader::OpenChunk(const char* szChunkName, CChunkFileFile* pcChunkFile, CFileBasic* pcFile)
{
	if (!mpcChunkFile->ReadChunkBegin(szChunkName))
	{
		return false;
	}
	pcChunkFile->Init(mpcChunkFile->GetChunkFile());
	pcFile->Init(pcChunkFile);
	pcFile->Open(EFM_Read);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What OpenChunk opened closed, and the chunk ended.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFileObjectReader::CloseChunk(CChunkFileFile* pcChunkFile, CFileBasic* pcFile)
{
	pcFile->Close();
	pcFile->Kill();
	pcChunkFile->Kill();
	return mpcChunkFile->ReadChunkEnd();
}

