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
#include "ChunkFileObjectWriter.h"
#include "ChunkFileSystemObjectReader.h"
#include "ExternalObjectDeserialiser.h"
#include "ExternalObjectSerialiser.h"
#include "ObjectDescriptions.h"
#include "ObjectFileGeneral.h"
#include "Objects.h"
#include "NamedObjectFile.h"


//////////////////////////////////////////////////////////////////////////
//
// szFilename as the folder it's in and its name less the object files'
// extension, which is how the objects' reader and writer are told of a
// file.
//
//////////////////////////////////////////////////////////////////////////
static void NamedObjectFileSplit(const char* szFilename, CChars* pszDirectory, CChars* pszName)
{
	CFileUtil	cFileUtil;
	CChars		szExtension;

	pszDirectory->Init(szFilename);
	cFileUtil.RemoveLastFromPath(pszDirectory);
	if (pszDirectory->Empty())
	{
		pszDirectory->Append(".");
	}
	pszName->Init();
	cFileUtil.GetFileName(pszName, szFilename);

	szExtension.Init(".");
	szExtension.Append(OBJECT_FILE_EXTENSION);
	if (pszName->EndsWithIgnoreCase(szExtension.Text()))
	{
		pszName->RemoveFromEnd(szExtension.Length());
	}
	szExtension.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A way in (a writer: it saves): the lock is held while pcObject and what
// it points to are written.
//
//////////////////////////////////////////////////////////////////////////
bool WriteNamedObjectFile(CBaseObject* pcObject, const char* szFilename, bool bDescribed)
{
	CObjectsGuard				cObjectsGuard(pcObject);
	CExternalObjectSerialiser	cSerialiser;
	CChunkFileObjectWriter		cWriter;
	CChars						szDirectory;
	CChars						szName;
	bool						bResult;

	NamedObjectFileSplit(szFilename, &szDirectory, &szName);
	cWriter.Init(szDirectory.Text(), "", szName.Text());
	cSerialiser.Init(&cWriter, bDescribed);
	bResult = cSerialiser.Write(pcObject);
	cSerialiser.Kill();
	cWriter.Kill();
	szName.Kill();
	szDirectory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A way in (a writer: it loads): the lock of the running thread's object
// system is held while the objects are read into it.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* ReadNamedObjectFile(const char* szFilename, const char* szObjectName, bool* pbDescribed, bool* pbMismatched)
{
	CObjectsGuard					cObjectsGuard(ObjectsCurrent());
	CExternalObjectDeserialiser		cDeserialiser;
	CChunkFileSystemObjectReader	cReader;
	CBaseObject*					pcObject;
	CFileUtil						cFileUtil;
	CChars							szDirectory;
	CChars							szName;
	CChars							szFile;

	NamedObjectFileSplit(szFilename, &szDirectory, &szName);
	szFile.Init(szDirectory);
	cFileUtil.AppendToPath(&szFile, szName.Text());
	szFile.Append(".");
	szFile.Append(OBJECT_FILE_EXTENSION);

	pcObject = NULL;
	if (pbDescribed)
	{
		*pbDescribed = false;
	}
	if (pbMismatched)
	{
		*pbMismatched = false;
	}
	if (cFileUtil.Exists(szFile.Text()))
	{
		cReader.Init(szDirectory.Text(), szName.Text());
		cDeserialiser.Init(&cReader, false, ObjectsCurrent());
		pcObject = cDeserialiser.Read(szObjectName);
		if (pbDescribed)
		{
			*pbDescribed = cDeserialiser.IsDescribed();
		}
		if (pbMismatched)
		{
			*pbMismatched = cDeserialiser.IsMismatched();
		}
		if ((pcObject == NULL) && cDeserialiser.IsMismatched())
		{
			gcLogger.Error2(__METHOD__, " Could not read [", szFile.Text(), "]: a class it holds isn't as it was written with.", NULL);
		}
		cDeserialiser.Kill();
		cReader.Kill();
	}
	szFile.Kill();
	szName.Kill();
	szDirectory.Kill();
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the file's field descriptions are read, if it has them: none of
// its objects is.
//
//////////////////////////////////////////////////////////////////////////
ENamedObjectFile NamedObjectFileKind(const char* szFilename)
{
	CChunkFileSystemObjectReader	cReader;
	CObjectDescriptions				cDescriptions;
	CFileUtil						cFileUtil;
	CChars							szDirectory;
	CChars							szName;
	CChars							szFile;
	ENamedObjectFile				eKind;

	NamedObjectFileSplit(szFilename, &szDirectory, &szName);
	szFile.Init(szDirectory);
	cFileUtil.AppendToPath(&szFile, szName.Text());
	szFile.Append(".");
	szFile.Append(OBJECT_FILE_EXTENSION);

	eKind = NOF_None;
	if (cFileUtil.Exists(szFile.Text()))
	{
		cReader.Init(szDirectory.Text(), szName.Text());
		if (cReader.Begin())
		{
			cDescriptions.Init();
			eKind = cReader.ReadDescriptions(&cDescriptions) ? NOF_Described : NOF_Plain;
			cDescriptions.Kill();
		}
		cReader.End();  //Closes what Begin opened, whether it read the file as chunks or not.
		cReader.Kill();
	}
	szFile.Kill();
	szName.Kill();
	szDirectory.Kill();
	return eKind;
}

