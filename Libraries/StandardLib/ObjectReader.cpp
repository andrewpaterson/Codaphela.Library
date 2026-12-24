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
#include "BaseLib/IndexedGeneral.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "Null.h"
#include "ObjectFileGeneral.h"
#include "ObjectHeader.h"
#include "Objects.h"
#include "ExternalObjectDeserialiser.h"
#include "ObjectSchema.h"
#include "ObjectReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::Init(CAbstractFile* pcFile, CDependentReadObjects* pcDependents)
{
	mpcDependents = pcDependents;
	mpcFileSchema = NULL;
	mpcSchema = NULL;
	mpcStoreObjects = NULL;
	muiBlockVersion = 0;
	mcFile.Init(pcFile);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectReader::Kill(void)
{
	mcFile.Kill();
	mpcDependents = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema of the file the object's from, whose classes were checked
// against the program's before anything was read; NULL, the default,
// for a store's record or a file without one.
//
//////////////////////////////////////////////////////////////////////////
void CObjectReader::SetFileSchema(CObjectSchema* pcFileSchema)
{
	mpcFileSchema = pcFileSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// The store's schema, by which a record's class number is its class's
// name; NULL, the default, for records that hold names.
//
//////////////////////////////////////////////////////////////////////////
void CObjectReader::SetSchema(CObjectSchema* pcSchema)
{
	mpcSchema = pcSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// The object system whose store the record is from: its header's class
// number is read by the schema of the layer that holds the record
// (CObjects::GetSchemaOfRecord), the store's own for a store of one.
//
//////////////////////////////////////////////////////////////////////////
void CObjectReader::SetStoreObjects(CObjects* pcObjects)
{
	mpcStoreObjects = pcObjects;
	mpcSchema = pcObjects->GetSchema();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::IsDescribed(void) const
{
	return mpcFileSchema != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what an object's Save wrote is a block (CObjectWriter::
// HasBlocks): in a file holding its schema and in a store's record.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::HasBlocks(void) const
{
	return IsDescribed() || (mpcSchema != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The version the class gave the block being read when it wrote it (see
// CBaseObject::SaveVersion).  A block of another version than the class
// saves now isn't read (CBaseObject::LoadSaveBlock).
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectReader::GetBlockVersion(void) const
{
	return muiBlockVersion;
}


//////////////////////////////////////////////////////////////////////////
//
// What GetBlockVersion gives while an object of a file without field
// descriptions is read: the version its class saves now, as a file
// without them is only ever read by the classes that wrote it.  Gives
// the version it replaces.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectReader::SetBlockVersion(uint32 uiVersion)
{
	uint32	uiOuterVersion;

	uiOuterVersion = muiBlockVersion;
	muiBlockVersion = uiVersion;
	return uiOuterVersion;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's length and version (CObjectWriter::BeginBlock): *piEnd is
// where it ends and *puiOuterVersion the version of the block it's in,
// for EndBlock.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::BeginBlock(filePos* piEnd, uint32* puiOuterVersion)
{
	filePos	iStart;
	lsize	uiLength;
	uint32	uiVersion;

	iStart = mcFile.GetFilePos();
	ReturnOnFalse(ReadSize(&uiLength));
	ReturnOnFalse(mcFile.ReadInt32(&uiVersion));
	*piEnd = iStart + (filePos)uiLength;
	*puiOuterVersion = muiBlockVersion;
	muiBlockVersion = uiVersion;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of the block is passed over.  Reading past it fails.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::EndBlock(filePos iEnd, uint32 uiOuterVersion)
{
	muiBlockVersion = uiOuterVersion;
	if (mcFile.GetFilePos() > iEnd)
	{
		return gcLogger.Error2(__METHOD__, " A Load read past the end of its block.", NULL);
	}
	return mcFile.Seek(iEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Logs szBefore, the header's identifier (class, index and name) and
// szAfter: a serialised object that couldn't be read.
//
//////////////////////////////////////////////////////////////////////////
static void LogHeaderError(const char* szMethod, const char* szBefore, CObjectHeader* pcHeader, const char* szAfter)
{
	CChars	sz;

	sz.Init();
	gcLogger.Error2(szMethod, szBefore, pcHeader->GetIdentifier(&sz), szAfter, NULL);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjectReader::Read(void)
{
	bool						bResult;
	filePos						iLength;
	filePos						iStart;
	lsize						iExpectedLength;
	CObjectHeader				sHeader;
	int32						iMagic;
	CBaseObject*				pcObject;
	CChars						szLengths;
	CObjectClassDescription*	pcDescription;

	iStart = mcFile.GetFilePos();
	bResult = ReadSize(&iExpectedLength);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Could not read serialised object length.", NULL);
		return NULL;
	}

	iMagic = OBJECT_DATA;
	bResult = mcFile.ReadInt32(&iMagic);
	if (bResult)
	{
		bResult = (iMagic == OBJECT_DATA);
	}
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Could not read serialised object magic or magic corrupt [", IntToString(iMagic, 16), "].", NULL);
		return NULL;
	}

	bResult = ReadObjectHeader(&sHeader);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Could not read serialised object header.", NULL);
		sHeader.Kill();
		return NULL;
	}

	if (IsDescribed())
	{
		pcDescription = mpcFileSchema->GetClass(sHeader.mszClassName.Text());
		if (pcDescription == NULL)
		{
			LogHeaderError(__METHOD__, " The class of serialised object [", &sHeader, "] isn't in its file's schema.");
			sHeader.Kill();
			return NULL;
		}
		if (pcDescription->meMatch != OCM_Matches)
		{
			//Its class was found as written with before anything was read (CObjects::CheckFileSchema), so the fields are as they are now.
			LogHeaderError(__METHOD__, " The class of serialised object [", &sHeader, "] wasn't matched with its file's schema.");
			sHeader.Kill();
			return NULL;
		}
	}
	pcObject = mpcDependents->AllocateForDeserialisation(&sHeader);
	if (pcObject == NULL)
	{
		LogHeaderError(__METHOD__, " Could not allocate serialised object [", &sHeader, "] header.");
		sHeader.Kill();
		return NULL;
	}

	bResult = pcObject->LoadManaged(this);
	if (!bResult)
	{
		LogHeaderError(__METHOD__, " Could not load serialised object [", &sHeader, "] fields.");
		sHeader.Kill();
		pcObject->GetObjectsThisIn()->ReplaceWithHollow(pcObject);
		return NULL;
	}

	iLength = mcFile.GetFilePos();
	bResult = (lsize)(iLength - iStart) == iExpectedLength;
	if (!bResult)
	{
		szLengths.Init("] should be [");
		szLengths.Append((uint64)iExpectedLength);
		szLengths.Append("] bytes long but [");
		szLengths.Append((uint64)(iLength - iStart));
		szLengths.Append("] were read.");
		LogHeaderError(__METHOD__, " Serialised object [", &sHeader, szLengths.Text());
		szLengths.Kill();
		sHeader.Kill();
		pcObject->GetObjectsThisIn()->ReplaceWithHollow(pcObject);
		return NULL;
	}
	sHeader.Kill();

	pcObject->SetDirty(false);
	pcObject->Initialised();
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadStoredHeapFroms(CBaseObject* pcThis)
{
	//The holders a serialised object was saved with, without loading its fields: they are skipped.  pcThis (the object in
	//memory) gives the layout of its embedded objects.  The holders go to the dependents' AddReverseDependent.
	filePos	iStart;
	lsize	iLength;
	int32	iMagic;

	iStart = mcFile.GetFilePos();
	if (!ReadSize(&iLength) || !mcFile.Seek(iStart + (filePos)iLength))
	{
		return gcLogger.Error2(__METHOD__, " Could not skip a serialised object's fields.", NULL);
	}
	if (!ReadSize(&iLength) || !mcFile.ReadInt32(&iMagic) || (iMagic != OBJECT_FROM_HEAP))
	{
		return gcLogger.Error2(__METHOD__, " Could not read a serialised object's froms header.", NULL);
	}
	return pcThis->LoadHeapFroms(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadHeapFroms(CBaseObject* pcThis)
{
	filePos			iStart;
	lsize			iExpectedLength;
	filePos			iLength;
	int32			iMagic;

	iStart = mcFile.GetFilePos();
	if (!ReadSize(&iExpectedLength))
	{
		return gcLogger.Error2(__METHOD__, " Could not read object stream size loading object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}
	if (!mcFile.ReadInt32(&iMagic) || (iMagic != OBJECT_FROM_HEAP))
	{
		return gcLogger.Error2(__METHOD__, " Could not read object froms magic loading object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}
	if (!pcThis->LoadHeapFroms(this))
	{
		return gcLogger.Error2(__METHOD__, " Could not LoadHeapFroms() object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}

	iLength = mcFile.GetFilePos();
	if ((lsize)(iLength - iStart) != iExpectedLength)
	{
		return gcLogger.Error2(__METHOD__, " Size mismatch expected stream length [", LongToString((uint64)iExpectedLength), "] but read length [", LongToString(iLength - iStart), "] reading object froms [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadIdentifier(CObjectIdentifier* pcObjectIdentifier)
{
	pcObjectIdentifier->Init();
	ReturnOnFalse(ReadInt32(&pcObjectIdentifier->miType));

	if (pcObjectIdentifier->miType == OBJECT_POINTER_NULL)
	{
		return true;
	}
	if ((pcObjectIdentifier->miType != OBJECT_POINTER_ID) && (pcObjectIdentifier->miType != OBJECT_POINTER_NAMED))
	{
		return false;
	}

	//An index, then (named) the name.
	ReturnOnFalse(ReadInt64(&pcObjectIdentifier->moi));
	if (pcObjectIdentifier->miType == OBJECT_POINTER_NAMED)
	{
		ReturnOnFalse(pcObjectIdentifier->mszObjectName.ReadChars(this));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of CObjectWriter::WriteSchema, into an initialised schema;
// false if the record isn't a schema's.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadSchema(CObjectSchema* pcSchema)
{
	lsize			iLength;
	int32			iMagic;
	CObjectHeader	sHeader;
	bool			bResult;

	ReturnOnFalse(ReadSize(&iLength));
	if (!mcFile.ReadInt32(&iMagic) || (iMagic != OBJECT_DATA))
	{
		return false;
	}
	if (!ReadObjectHeader(&sHeader))
	{
		sHeader.Kill();
		return false;
	}
	bResult = (sHeader.moi == SCHEMA_O_INDEX) && sHeader.mszClassName.Equals(CObjectSchema::StaticClassName());
	sHeader.Kill();
	return bResult && pcSchema->Read(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadObjectHeader(CObjectHeader* pcObjectHeader)
{
	uint16			uiClassType;
	const char*		szClassName;
	CObjectSchema*	pcSchema;

	pcObjectHeader->Init();
	ReturnOnFalse(ReadIdentifier(pcObjectHeader));
	if (mpcSchema == NULL)
	{
		return pcObjectHeader->mszClassName.ReadChars(this);
	}

	ReturnOnFalse(ReadInt16(&uiClassType));
	pcObjectHeader->muiClassType = uiClassType;
	if (uiClassType == BCT_ObjectSchema)
	{
		szClassName = CObjectSchema::StaticClassName();
	}
	else
	{
		pcSchema = (mpcStoreObjects != NULL) ? mpcStoreObjects->GetSchemaOfRecord(pcObjectHeader->moi) : mpcSchema;
		szClassName = pcSchema->GetClassName(uiClassType);
		if (szClassName == NULL)
		{
			return gcLogger.Error2(__METHOD__, " The record of index [", IndexToString(pcObjectHeader->moi), "] is of class number [", IntToString((int32)uiClassType), "], which the store's schema doesn't hold.", NULL);
		}
	}
	pcObjectHeader->mszClassName.Init(szClassName);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CObjectReader::Read(void* pvDest, lsize iSize, lsize iCount)
{
	return mcFile.Read(pvDest, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer's identifier and, unless it's NULL, which of the object's
// embedded objects it points to.  ReadIdentifier refuses unknown types.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadPointerHeader(CPointerHeader* pcHeader)
{
	bool	bResult;

	pcHeader->Init();
	ReturnOnFalse(ReadIdentifier(pcHeader));
	if (pcHeader->miType == OBJECT_POINTER_NULL)
	{
		return true;
	}

	bResult = ReadInt16(&pcHeader->muiNumEmbedded);
	bResult &= ReadInt16(&pcHeader->muiEmbeddedIndex);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadPointer(CPointer* ppObject)
{
	ppObject->UnsafeClearObject();
	return ReadDependent(ppObject->ObjectPtr(), (CBaseObject*)ppObject->Embedding());
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer in pcContaining: *ppcObjectPtr is pointed at what it points to
// once that's known.  A NULL pointer is read as NULL: the place it's read
// into (an array's element) needn't be cleared already.  A pointer to an
// object the store no longer has is NULL too, and *pbMissing true, which
// it isn't for one that was saved NULL.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: one reads a pointer and the other a holder, which can't be missing.
bool CObjectReader::ReadDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining, bool* pbMissing)
{
	CPointerHeader	cHeader;
	bool			bResult;
	bool			bMissing;

	bMissing = false;
	*ppcObjectPtr = NULL;
	bResult = ReadPointerHeader(&cHeader);
	if (bResult && (cHeader.miType != OBJECT_POINTER_NULL))
	{
		bResult = mpcDependents->AddDependent(&cHeader, ppcObjectPtr, pcContaining, cHeader.muiNumEmbedded, cHeader.muiEmbeddedIndex, &bMissing);
	}
	cHeader.Kill();
	SafeAssign(pbMissing, bMissing);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads past a pointer.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipDependent(void)
{
	CPointerHeader	cHeader;
	bool			bResult;

	bResult = ReadPointerHeader(&cHeader);
	cHeader.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An object that points to pcContaining.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadReverseDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining)
{
	CPointerHeader	cHeader;
	bool			bResult;

	SafeAssign(ppcObjectPtr, NULL);
	bResult = ReadPointerHeader(&cHeader);
	if (bResult && (cHeader.miType != OBJECT_POINTER_NULL))
	{
		bResult = mpcDependents->AddReverseDependent(&cHeader, ppcObjectPtr, pcContaining, cHeader.muiNumEmbedded, cHeader.muiEmbeddedIndex);
	}
	cHeader.Kill();
	return bResult;
}

