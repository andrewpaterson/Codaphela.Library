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
GNU General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ChunkFile.h"
#include "BaseLib/ChunkFileFileSystem.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StringHelper.h"
#include "ChunkFileObjectReader.h"
#include "ChunkFileObjectWriter.h"
#include "ObjectFileGeneral.h"
#include "ObjectReader.h"
#include "ObjectWriter.h"
#include "SerialisedObject.h"
#include "EvolverFile.h"


//How deep embedded objects are followed before a schema is taken to be broken (one embedding itself).
#define EVOLVER_FILE_MAX_DEPTH	64


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareEvolverFileRecord(const void* pv1, const void* pv2)
{
	OIndex	oi1;
	OIndex	oi2;

	oi1 = ((SEvolverFileRecord*)pv1)->oi;
	oi2 = ((SEvolverFileRecord*)pv2)->oi;
	if (oi1 < oi2)
	{
		return -1;
	}
	return (oi1 > oi2) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFilename (its extension optional) read whole: its schema
// and each of its records.  False, logged, if it can't be read or holds
// no schema.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Init(const char* szFilename)
{
	CFileUtil	cFileUtil;
	CChars		szExtension;

	mszDirectory.Init(szFilename);
	cFileUtil.RemoveLastFromPath(&mszDirectory);
	if (mszDirectory.Empty())
	{
		mszDirectory.Append(".");
	}
	mszName.Init();
	cFileUtil.GetFileName(&mszName, szFilename);
	szExtension.Init(".");
	szExtension.Append(OBJECT_FILE_EXTENSION);
	if (mszName.EndsWithIgnoreCase(szExtension.Text()))
	{
		mszName.RemoveFromEnd(szExtension.Length());
	}
	szExtension.Kill();

	mcSchema.Init();
	masRecords.Init();
	mcNames.Init();
	moiNext = FIRST_O_INDEX;
	return ReadRecords();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolverFile::Kill(void)
{
	size	i;

	for (i = 0; i < masRecords.NumElements(); i++)
	{
		masRecords.Get(i)->szName.Kill();
		gcSystemAllocator.Free(masRecords.Get(i)->pvData);
	}
	masRecords.Kill();
	mcNames.Kill();
	mcSchema.Kill();
	mszName.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file's path with the chunk file name szName, and its extension.
//
//////////////////////////////////////////////////////////////////////////
void CEvolverFile::FileName(const char* szName, CChars* pszFilename)
{
	CFileUtil	cFileUtil;

	pszFilename->Init(mszDirectory);
	cFileUtil.AppendToPath(pszFilename, szName);
	pszFilename->Append(".");
	pszFilename->Append(OBJECT_FILE_EXTENSION);
}


//////////////////////////////////////////////////////////////////////////
//
// The file's schema, then each record by its chunk's name, and the
// schema made into a store's schema record.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::ReadRecords(void)
{
	CChars					szFilename;
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;
	CChunkFileObjectReader	cReader;
	SChunkFilenameIterator	sIter;
	CArrayChars				aszNames;
	char*					szName;
	CSerialisedObject*		pcSerialised;
	size					i;
	bool					bResult;

	FileName(mszName.Text(), &szFilename);
	if (!CFileUtil().Exists(szFilename.Text()))
	{
		gcLogger.Error2(__METHOD__, " The file [", szFilename.Text(), "] doesn't exist.", NULL);
		szFilename.Kill();
		return false;
	}
	cChunkFile.Init(DiskFile(szFilename.Text()));
	cFileSystem.Init(&cChunkFile);
	if (!cFileSystem.ReadOpen())
	{
		gcLogger.Error2(__METHOD__, " The file [", szFilename.Text(), "] isn't a chunk file of objects.", NULL);
		cFileSystem.Kill();
		cChunkFile.Kill();
		szFilename.Kill();
		return false;
	}
	cReader.Init(&cFileSystem);

	bResult = cReader.HoldsSchema() && cReader.ReadSchema(&mcSchema);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " The file [", szFilename.Text(), "] holds no schema it can be evolved from.", NULL);
	}

	//The names first: a record read moves the file system off the chunk being iterated.
	aszNames.Init();
	szName = cFileSystem.StartNameIteration(&sIter);
	while (szName)
	{
		if (StringCompare(szName, OBJECT_SCHEMA_CHUNK) != 0)
		{
			aszNames.Add(szName);
		}
		szName = cFileSystem.IterateName(&sIter);
	}
	if (!cFileSystem.StopIteration(&sIter))
	{
		gcLogger.Error2(__METHOD__, " The file [", szFilename.Text(), "] can't be read from its start again.", NULL);
		bResult = false;
	}

	for (i = 0; bResult && (i < aszNames.NumElements()); i++)
	{
		pcSerialised = cReader.Read(aszNames.GetText(i));
		if (pcSerialised == NULL)
		{
			gcLogger.Error2(__METHOD__, " The object [", aszNames.GetText(i), "] of file [", szFilename.Text(), "] can't be read.", NULL);
			bResult = false;
		}
		else
		{
			bResult = ReadRecord(pcSerialised);
			gcSystemAllocator.Free(pcSerialised);
		}
	}
	aszNames.Kill();

	cReader.Kill();
	cFileSystem.ReadClose();
	cFileSystem.Kill();
	cChunkFile.Kill();
	szFilename.Kill();
	return bResult && MakeSchemaRecord();
}


//////////////////////////////////////////////////////////////////////////
//
// A record of the file held as a store's: its header's class name made
// the schema's number, and a froms part, listing no holder, after it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: each hands a memory file's buffer to its own sink (Store, Put) with its own arguments before
//closing it; a helper would need a callback.
bool CEvolverFile::ReadRecord(CSerialisedObject* pcSerialised)
{
	CMemoryFile		cIn;
	CObjectReader	cReader;
	CObjectHeader	sHeader;
	CMemoryFile		cOut;
	CObjectWriter	cWriter;
	lsize			uiLength;
	int32			iMagic;
	filePos			iFields;
	filePos			iEnd;
	filePos			iFroms;
	size			uiObjects;
	size			i;
	bool			bResult;

	uiLength = pcSerialised->GetLength();
	cIn.Init(pcSerialised, uiLength);
	cIn.Open(EFM_Read);
	cReader.Init(&cIn, NULL);
	bResult = cReader.ReadSize(&uiLength) && cReader.ReadInt32(&iMagic) && (iMagic == OBJECT_DATA) && cReader.ReadObjectHeader(&sHeader);
	iFields = cReader.mcFile.GetFilePos();
	cIn.Close();
	cReader.Kill();
	cIn.Kill();
	if (!bResult)
	{
		return gcLogger.Error2(__METHOD__, " A record of the file doesn't start as an object's.", NULL);
	}

	sHeader.muiClassType = mcSchema.GetClassType(sHeader.mszClassName.Text());
	uiObjects = 0;
	if ((sHeader.muiClassType == SCHEMA_NO_CLASS_TYPE) || !CountObjects(sHeader.mszClassName.Text(), &uiObjects, 0))
	{
		gcLogger.Error2(__METHOD__, " The record of index [", IndexToString(sHeader.moi), "] is of class [", sHeader.mszClassName.Text(), "], which the file's schema doesn't describe.", NULL);
		sHeader.Kill();
		return false;
	}

	cOut.Init();
	cOut.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cOut, NULL);
	cWriter.SetSchema(&mcSchema);
	bResult = cWriter.WriteSize((lsize)0) && cWriter.WriteInt32(OBJECT_DATA) && cWriter.WriteObjectHeader(&sHeader);
	bResult = bResult && cWriter.WriteData(RemapSinglePointer(pcSerialised, (size)iFields), uiLength - (lsize)iFields);
	iEnd = cWriter.mcFile.GetFilePos();
	bResult = bResult && cWriter.mcFile.Seek(0) && cWriter.WriteSize((lsize)iEnd) && cWriter.mcFile.Seek(iEnd);
	bResult = bResult && cWriter.BeginBlock(OBJECT_FROM_HEAP, &iFroms);
	for (i = 0; bResult && (i < uiObjects); i++)
	{
		bResult = cWriter.WriteSize((lsize)0);
	}
	bResult = bResult && cWriter.EndBlock(iFroms);
	bResult = bResult && Store(sHeader.moi, sHeader.IsNamed() ? sHeader.mszObjectName.Text() : NULL, cOut.GetBufferPointer(), cOut.GetBufferSize(), true, false);
	cOut.Close();
	cWriter.Kill();
	cOut.Kill();
	sHeader.Kill();
	if (!bResult)
	{
		return gcLogger.Error2(__METHOD__, " A record of the file can't be held as a store's.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many objects an object of the class is, by the file's schema: the
// object and each embedded in it, at every depth, each of which has its
// list of holders in a store's record.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::CountObjects(const char* szClassName, size* puiCount, size uiDepth)
{
	CObjectClassDescription*	pcDescription;
	size						i;

	pcDescription = mcSchema.GetClass(szClassName);
	if ((pcDescription == NULL) || (uiDepth > EVOLVER_FILE_MAX_DEPTH))
	{
		return false;
	}
	(*puiCount)++;
	for (i = 0; i < pcDescription->macEmbedded.NumElements(); i++)
	{
		ReturnOnFalse(CountObjects(pcDescription->macEmbedded.Get(i)->szClass.Text(), puiCount, uiDepth + 1));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The file's schema held as a store's schema record, where the object
// system reads it.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::MakeSchemaRecord(void)
{
	CMemoryFile		cMemory;
	CObjectWriter	cWriter;
	bool			bResult;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	cWriter.SetSchema(&mcSchema);
	bResult = cWriter.WriteSchema(&mcSchema);
	bResult = bResult && Store(SCHEMA_O_INDEX, SCHEMA_OBJECT_NAME, cMemory.GetBufferPointer(), cMemory.GetBufferSize(), true, true);
	cMemory.Close();
	cWriter.Kill();
	cMemory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The evolved file written beside the file, each record as a file holds
// it with its class by pcSchema (the store's schema as the evolver left
// it), then pcSchema; then put in the file's place.  False, logged, if
// it can't be: the file is as it was, and the evolved file is left
// beside it if only the rename failed.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Write(CObjectSchema* pcSchema)
{
	CChunkFileObjectWriter	cWriter;
	CMemoryFile				cMemory;
	CFileUtil				cFileUtil;
	CChars					szEvolvedName;
	CChars					szEvolved;
	CChars					szFilename;
	SEvolverFileRecord*		psRecord;
	size					i;
	bool					bResult;

	szEvolvedName.Init(mszName);
	szEvolvedName.Append(".Evolved");
	FileName(szEvolvedName.Text(), &szEvolved);
	FileName(mszName.Text(), &szFilename);
	cFileUtil.Delete(szEvolved.Text());

	cWriter.Init(mszDirectory.Text(), "", szEvolvedName.Text());
	bResult = cWriter.Begin();
	for (i = 0; bResult && (i < masRecords.NumElements()); i++)
	{
		psRecord = masRecords.Get(i);
		if (psRecord->oi != SCHEMA_O_INDEX)
		{
			cMemory.Init();
			cMemory.Open(EFM_ReadWrite_Create);
			bResult = ToFileRecord(psRecord, pcSchema, &cMemory);
			bResult = bResult && cWriter.Write((CSerialisedObject*)cMemory.GetBufferPointer());
			cMemory.Kill();
			if (!bResult)
			{
				gcLogger.Error2(__METHOD__, " The record of index [", IndexToString(psRecord->oi), "] can't be written to the evolved file.", NULL);
			}
		}
	}
	bResult = bResult && cWriter.WriteSchema(pcSchema);
	bResult = cWriter.End() && bResult;
	cWriter.Kill();

	if (!bResult)
	{
		cFileUtil.Delete(szEvolved.Text());
		gcLogger.Error2(__METHOD__, " The evolved file [", szEvolved.Text(), "] can't be written: the file [", szFilename.Text(), "] is as it was.", NULL);
	}
	else if (!cFileUtil.Rename(szEvolved.Text(), szFilename.Text()))
	{
		bResult = gcLogger.Error2(__METHOD__, " The evolved file [", szEvolved.Text(), "] can't be put in the place of the file [", szFilename.Text(), "]: it is left beside it.", NULL);
	}
	szFilename.Kill();
	szEvolved.Kill();
	szEvolvedName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A store's record as a file holds it, into pcFile, which is left
// closed: its object part only, with its class's name, by pcSchema, in
// place of its number.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::ToFileRecord(SEvolverFileRecord* psRecord, CObjectSchema* pcSchema, CMemoryFile* pcFile)
{
	CMemoryFile		cIn;
	CObjectReader	cReader;
	CObjectHeader	sHeader;
	CObjectWriter	cWriter;
	lsize			uiLength;
	int32			iMagic;
	filePos			iFields;
	filePos			iEnd;
	bool			bResult;

	cIn.Init(psRecord->pvData, psRecord->uiSize);
	cIn.Open(EFM_Read);
	cReader.Init(&cIn, NULL);
	cReader.SetSchema(pcSchema);
	bResult = cReader.ReadSize(&uiLength) && cReader.ReadInt32(&iMagic) && (iMagic == OBJECT_DATA) && cReader.ReadObjectHeader(&sHeader);
	iFields = cReader.mcFile.GetFilePos();
	cIn.Close();
	cReader.Kill();
	cIn.Kill();
	if (!bResult || (uiLength > psRecord->uiSize) || ((lsize)iFields > uiLength))
	{
		return false;
	}

	cWriter.Init(pcFile, NULL);
	bResult = cWriter.WriteSize((lsize)0) && cWriter.WriteInt32(OBJECT_DATA) && cWriter.WriteObjectHeader(&sHeader);
	bResult = bResult && cWriter.WriteData(RemapSinglePointer(psRecord->pvData, (size)iFields), uiLength - (lsize)iFields);
	iEnd = cWriter.mcFile.GetFilePos();
	bResult = bResult && cWriter.mcFile.Seek(0) && cWriter.WriteSize((lsize)iEnd) && cWriter.mcFile.Seek(iEnd);
	pcFile->Close();
	cWriter.Kill();
	sHeader.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The position of the record of oi in masRecords, or where it would go.
//
//////////////////////////////////////////////////////////////////////////
size CEvolverFile::FindPosition(OIndex oi, bool* pbFound)
{
	SEvolverFileRecord	sKey;
	size					iIndex;

	sKey.oi = oi;
	*pbFound = masRecords.FindInSorted(&sKey, CompareEvolverFileRecord, &iIndex);
	return iIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SEvolverFileRecord* CEvolverFile::Find(OIndex oi)
{
	bool	bFound;
	size	uiPosition;

	uiPosition = FindPosition(oi, &bFound);
	return bFound ? masRecords.Get(uiPosition) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The record of oi given pvData: added if bMayAdd and it isn't held,
// replaced if bMayReplace and it is.  A record given a name keeps it, one
// given none keeps the name it had.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Store(OIndex oi, const char* szName, void* pvData, lsize uiDataSize, bool bMayAdd, bool bMayReplace)
{
	bool				bFound;
	size				uiPosition;
	SEvolverFileRecord*	psRecord;
	void*				pvCopy;

	uiPosition = FindPosition(oi, &bFound);
	if ((bFound && !bMayReplace) || (!bFound && !bMayAdd))
	{
		return false;
	}
	pvCopy = gcSystemAllocator.Malloc((size)uiDataSize);
	if (pvCopy == NULL)
	{
		return false;
	}
	memcpy(pvCopy, pvData, (size)uiDataSize);

	if (bFound)
	{
		psRecord = masRecords.Get(uiPosition);
		gcSystemAllocator.Free(psRecord->pvData);
	}
	else
	{
		psRecord = masRecords.InsertAt(uiPosition);
		psRecord->oi = oi;
		psRecord->szName.Init();
	}
	psRecord->pvData = pvCopy;
	psRecord->uiSize = uiDataSize;
	if ((szName != NULL) && (szName[0] != '\0') && !psRecord->szName.Equals(szName))
	{
		if (!psRecord->szName.Empty())
		{
			mcNames.Remove(psRecord->szName.Text());
		}
		psRecord->szName.Set(szName);
		mcNames.Put(szName, &oi);
	}
	if ((oi != SCHEMA_O_INDEX) && (oi >= moiNext))
	{
		moiNext = oi + 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Add(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Store(oi, NULL, pvData, uiDataSize, true, false);
}
bool CEvolverFile::Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	return Store(oi, szName, pvData, uiDataSize, true, false);
}
bool CEvolverFile::Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Store(oi, pszName->Text(), pvData, uiDataSize, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A Set without a size keeps the record's.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Set(OIndex oi, void* pvData)
{
	SEvolverFileRecord*	psRecord;

	psRecord = Find(oi);
	return (psRecord != NULL) && Store(oi, NULL, pvData, psRecord->uiSize, false, true);
}
bool CEvolverFile::Set(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Store(oi, NULL, pvData, uiDataSize, false, true);
}
bool CEvolverFile::Set(const char* szName, void* pvData)
{
	return Set(GetIndex(szName), pvData);
}
bool CEvolverFile::Set(const char* szName, void* pvData, lsize uiDataSize)
{
	return Set(GetIndex(szName), pvData, uiDataSize);
}
bool CEvolverFile::Set(CChars* pszName, void* pvData)
{
	return Set(GetIndex(pszName), pvData);
}
bool CEvolverFile::Set(CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Set(GetIndex(pszName), pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Store(oi, NULL, pvData, uiDataSize, true, true);
}
bool CEvolverFile::Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	return Store(oi, szName, pvData, uiDataSize, true, true);
}
bool CEvolverFile::Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Store(oi, pszName->Text(), pvData, uiDataSize, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Remove(OIndex oi)
{
	bool				bFound;
	size				uiPosition;
	SEvolverFileRecord*	psRecord;

	uiPosition = FindPosition(oi, &bFound);
	if (!bFound)
	{
		return false;
	}
	psRecord = masRecords.Get(uiPosition);
	if (!psRecord->szName.Empty())
	{
		mcNames.Remove(psRecord->szName.Text());
	}
	psRecord->szName.Kill();
	gcSystemAllocator.Free(psRecord->pvData);
	masRecords.RemoveAt(uiPosition, true);
	return true;
}
bool CEvolverFile::Remove(const char* szName)
{
	return Remove(GetIndex(szName));
}
bool CEvolverFile::Remove(CChars* pszName)
{
	return Remove(GetIndex(pszName));
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is written until Write: the records are held.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Flush(void)
{
	return true;
}
bool CEvolverFile::Flush(bool bClearCache)
{
	return true;
}
bool CEvolverFile::IsWriteThrough(void)
{
	return false;
}
bool CEvolverFile::CommitSoFar(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing waits for a commit: the file is written at the end.
//
//////////////////////////////////////////////////////////////////////////
lsize CEvolverFile::UncommittedBytes(void)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// *puiDataSize, if given, is set to the record's size; as much of it as
// fits uiMaxDataSize is copied to pvData, if given.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::CopyOut(SEvolverFileRecord* psRecord, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	if (psRecord == NULL)
	{
		return false;
	}
	SafeAssign(puiDataSize, psRecord->uiSize);
	if (pvData != NULL)
	{
		memcpy(pvData, psRecord->pvData, (size)((psRecord->uiSize < uiMaxDataSize) ? psRecord->uiSize : uiMaxDataSize));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Get(OIndex oi, void* pvData)
{
	SEvolverFileRecord*	psRecord;

	psRecord = Find(oi);
	return (psRecord != NULL) && CopyOut(psRecord, NULL, pvData, psRecord->uiSize);
}
bool CEvolverFile::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return CopyOut(Find(oi), puiDataSize, pvData, uiMaxDataSize);
}
bool CEvolverFile::Get(const char* szName, void* pvData)
{
	return Get(GetIndex(szName), pvData);
}
bool CEvolverFile::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return Get(GetIndex(szName), puiDataSize, pvData, uiMaxDataSize);
}
bool CEvolverFile::Get(CChars* pszName, void* pvData)
{
	return Get(GetIndex(pszName), pvData);
}
bool CEvolverFile::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return Get(GetIndex(pszName), puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::GetName(OIndex oi, CChars* pszName)
{
	SEvolverFileRecord*	psRecord;

	psRecord = Find(oi);
	if ((psRecord == NULL) || psRecord->szName.Empty())
	{
		return false;
	}
	pszName->Append(psRecord->szName);
	return true;
}
bool CEvolverFile::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	SEvolverFileRecord*	psRecord;
	size				uiLength;

	psRecord = Find(oi);
	if ((psRecord == NULL) || psRecord->szName.Empty())
	{
		return false;
	}
	uiLength = psRecord->szName.Length();
	SafeAssign(puiNameLength, uiLength);
	if ((szName != NULL) && (uiMaxNameLength > 0))
	{
		if (uiLength >= uiMaxNameLength)
		{
			uiLength = uiMaxNameLength - 1;
		}
		memcpy(szName, psRecord->szName.Text(), uiLength);
		szName[uiLength] = '\0';
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolverFile::GetIndex(const char* szName)
{
	OIndex*	poi;

	if (szName == NULL)
	{
		return INVALID_O_INDEX;
	}
	poi = mcNames.Get(szName);
	return (poi != NULL) ? *poi : INVALID_O_INDEX;
}
OIndex CEvolverFile::GetIndex(CChars* pszName)
{
	return GetIndex(pszName->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::Contains(OIndex oi)
{
	return Find(oi) != NULL;
}
bool CEvolverFile::Contains(const char* szName)
{
	return GetIndex(szName) != INVALID_O_INDEX;
}
bool CEvolverFile::Contains(CChars* pszName)
{
	return GetIndex(pszName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
// The records in index order, the iterator's iIndex the position of the
// next.
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolverFile::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	return IterateFrom(psIterator, 0, pvData, piDataSize, iMaxDataSize);
}
OIndex CEvolverFile::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	return IterateFrom(psIterator, psIterator->iIndex, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolverFile::IterateFrom(SIndexTreeFileIterator* psIterator, size uiPosition, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	SEvolverFileRecord*	psRecord;

	psRecord = masRecords.SafeGet(uiPosition);
	if (psRecord == NULL)
	{
		psIterator->iIndex = masRecords.NumElements();
		return INVALID_O_INDEX;
	}
	psIterator->iIndex = uiPosition + 1;
	CopyOut(psRecord, piDataSize, pvData, iMaxDataSize);
	return psRecord->oi;
}


//////////////////////////////////////////////////////////////////////////
//
// The named records in index order.  szKey must hold the longest name.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	return IterateNameFrom(psIterator, 0, szKey, poi);
}
bool CEvolverFile::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	return IterateNameFrom(psIterator, psIterator->iIndex, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFile::IterateNameFrom(SIndexTreeFileIterator* psIterator, size uiPosition, char* szKey, OIndex* poi)
{
	SEvolverFileRecord*	psRecord;
	size				i;

	for (i = uiPosition; i < masRecords.NumElements(); i++)
	{
		psRecord = masRecords.Get(i);
		if (!psRecord->szName.Empty())
		{
			psIterator->iIndex = i + 1;
			if (szKey != NULL)
			{
				memcpy(szKey, psRecord->szName.Text(), psRecord->szName.Length() + 1);
			}
			SafeAssign(poi, psRecord->oi);
			return true;
		}
	}
	psIterator->iIndex = masRecords.NumElements();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The indices of objects the run makes: after every index the file holds.
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolverFile::GetNext(void)
{
	OIndex	oi;

	oi = moiNext;
	moiNext++;
	return oi;
}
OIndex CEvolverFile::PeekNext(void)
{
	return moiNext;
}

