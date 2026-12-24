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
#include "BaseLib/ErrorTypes.h"
#include "ObjectFileGeneral.h"
#include "ObjectsLock.h"
#include "PointerObject.h"
#include "Object.h"
#include "Objects.h"
#include "Classes.h"
#include "ObjectSchema.h"
#include "ObjectWriter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::Init(CAbstractFile* pcFile, CDependentWriteObjects* pcDependentObjects)
{
	mpcDependentObjects = pcDependentObjects;
	mpcFileSchema = NULL;
	mpcSchema = NULL;
	mpcStoreObjects = NULL;
	mbTransientAllowed = false;

	mcFile.Init(pcFile);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema of the file the object is written to, which its class is
// added to; NULL, the default, for a store's record or a file without
// one.
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::SetFileSchema(CObjectSchema* pcFileSchema)
{
	mpcFileSchema = pcFileSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// The store's schema: a record's header then holds its class's number,
// the class's in the store and in memory alike, in place of its name.
// NULL, the default, writes names.
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::SetSchema(CObjectSchema* pcSchema)
{
	mpcSchema = pcSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose store the record is for: it is told of each object the record
// points at, so that one never stored is saved too.  NULL, the default,
// for a file.
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::SetStoreObjects(CObjects* pcObjects)
{
	mpcStoreObjects = pcObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::IsDescribed(void) const
{
	return mpcFileSchema != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what an object's Save writes is a block, with its length and
// its class's version: in a file holding its schema and in a store's
// record, so that a reader of the schema it was written with (the
// evolver) can pass over it.  A file without a schema has none.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::HasBlocks(void) const
{
	return IsDescribed() || (mpcSchema != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A block's length, written by EndBlock once its contents are, then its
// version; *piStart is where it starts, for EndBlock.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::BeginBlock(uint32 uiVersion, filePos* piStart)
{
	*piStart = mcFile.GetFilePos();
	ReturnOnFalse(WriteSize((lsize)0));
	return mcFile.WriteInt32(uiVersion);
}


//////////////////////////////////////////////////////////////////////////
//
// The block begun at iStart is the length of what's been written since,
// its length and version included.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::EndBlock(filePos iStart)
{
	filePos	iEnd;

	iEnd = mcFile.GetFilePos();
	if (!mcFile.Seek(iStart) || !WriteSize((lsize)(iEnd - iStart)))
	{
		return false;
	}
	return mcFile.Seek(iEnd);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::Kill(void)
{
	mcFile.Kill();

	mpcDependentObjects = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::Write(CBaseObject* pcThis)
{
	filePos					iStart;
	filePos					iLength;
	CObjectHeader			sHeader;
	CObjectsFieldsLock*		pcFieldsLock;
	bool					bSaved;
	bool					bAdded;

	if (!pcThis)
	{
		return gcLogger.Error2(__METHOD__, " Cannot serialise a NULL object.", NULL);
	}
	if (pcThis->IsTransient())
	{
		return gcLogger.Error2(__METHOD__, " Cannot save object [", ObjectToString(pcThis), "]: it is transient.", NULL);
	}

	//The length, written once the object has been, counts from where the object starts.
	iStart = mcFile.GetFilePos();
	if (!WriteSize((lsize)0))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object stream size saving object [", ObjectToString(pcThis), "].", NULL);
	}
	if (!mcFile.WriteInt32(OBJECT_DATA))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object magic saving object [", ObjectToString(pcThis), "].", NULL);
	}

	InitObjectHeader(&sHeader, pcThis);
	sHeader.muiClassType = (uint32)pcThis->GetClass()->GetType();
	if (!WriteObjectHeader(&sHeader))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object header saving object [", ObjectToString(pcThis), "].", NULL);
	}
	if (IsDescribed() && !mpcFileSchema->AddObjectClasses(pcThis, &bAdded))
	{
		return gcLogger.Error2(__METHOD__, " Could not add the class of object [", ObjectToString(pcThis), "] to the file's schema.", NULL);
	}
	//The object's lock over its fields, if it has one, is held while every field is read.  A flush has taken it
	//already, before the object system's lock; taken again, it is recursive.
	pcFieldsLock = pcThis->FieldsLock();
	if (pcFieldsLock)
	{
		pcFieldsLock->Lock();
	}
	bSaved = pcThis->SaveManaged(this);
	if (pcFieldsLock)
	{
		pcFieldsLock->Unlock();
	}
	if (!bSaved)
	{
		return gcLogger.Error2(__METHOD__, " Could not Save() object [", ObjectToString(pcThis), "].", NULL);
	}

	iLength = mcFile.GetFilePos();
	if (!mcFile.Seek(iStart) || !WriteSize((lsize)(iLength - iStart)))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object stream size saving object [", ObjectToString(pcThis), "].", NULL);
	}
	return mcFile.Seek(iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteHeapFroms(CBaseObject* pcThis)
{
	filePos			iStart;
	filePos			iLength;

	iStart = mcFile.GetFilePos();
	if (!WriteSize((lsize)0))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object stream size saving object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}
	if (!mcFile.WriteInt32(OBJECT_FROM_HEAP))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object froms magic saving object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}
	if (!pcThis->SaveHeapFroms(this))
	{
		return gcLogger.Error2(__METHOD__, " Could not SaveHeapFroms() object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}

	iLength = mcFile.GetFilePos();
	if (!mcFile.Seek(iStart) || !WriteSize((lsize)(iLength - iStart)))
	{
		return gcLogger.Error2(__METHOD__, " Could not write object stream size saving object [", ObjectToString(pcThis), "] 'froms'.", NULL);
	}

	return mcFile.Seek(iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WritePointer(CPointer& pObject)
{
	CEmbeddedObject* pcEmbeddedObject;

	pcEmbeddedObject = pObject.Object();
	return WriteDependent(pcEmbeddedObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WritePointer(CPointer* ppObject)
{
	CEmbeddedObject* pcEmbeddedObject;

	pcEmbeddedObject = ppObject->Object();
	return WriteDependent(pcEmbeddedObject);
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer that may point at a transient object, written as NULL if it
// does: for a field declared M_TransientPointer, and a class's own Save.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteTransientPointer(CPointer& pObject)
{
	return WriteDependent(pObject.Object(), true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteTransientPointer(CPointer* ppObject)
{
	return WriteDependent(ppObject->Object(), true);
}


//////////////////////////////////////////////////////////////////////////
//
// An object holding the one written, in its holders list: a transient
// holder is written as NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteHolder(CBaseObject* pcHolder)
{
	return WriteDependent(pcHolder, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the members of the collection being saved may be transient:
// set round a collection declared M_TransientEmbedded.  Returns what it
// was, to be set back.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::AllowTransient(bool bAllowed)
{
	bool	bWas;

	bWas = mbTransientAllowed;
	mbTransientAllowed = bAllowed;
	return bWas;
}


//////////////////////////////////////////////////////////////////////////
//
// An object pointed to.  A transient one is an error that fails the save
// unless the collection being saved is declared M_TransientEmbedded.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteDependent(CEmbeddedObject* pcDependent)
{
	bool	bResult;

	bResult = WriteDependent(pcDependent, mbTransientAllowed);
	if (bResult && (mpcStoreObjects != NULL) && (pcDependent != NULL))
	{
		mpcStoreObjects->HeldByRecord(pcDependent->GetEmbeddingContainer());
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteDependent(CEmbeddedObject* pcDependent, bool bTransientAllowed)
{
	bool				bResult;
	CBaseObject*		pcContainer;
	size				iEmbeddedIndex;
	size				iNumEmbedded;
	CObjectIdentifier	sIdentifier;

	//A transient object is written as NULL where it may be (a declared field or collection, a holders list), and so
	//isn't written after this one.  Anywhere else it is an error: it would come back NULL with nothing to make it again.
	if (pcDependent && pcDependent->GetEmbeddingContainer()->IsTransient() && !bTransientAllowed)
	{
		return gcLogger.Error2(__METHOD__, " Cannot write a pointer to transient object {", ObjectToString(pcDependent), "}: only a field declared M_TransientPointer, or a collection declared M_TransientEmbedded, may hold one.", NULL);
	}
	if (pcDependent && !pcDependent->GetEmbeddingContainer()->IsTransient())
	{
		pcContainer = pcDependent->GetEmbeddingContainer();
		iEmbeddedIndex = pcContainer->GetEmbeddedIndex(pcDependent);
		if (iEmbeddedIndex == ARRAY_ELEMENT_NOT_FOUND)
		{
			return gcLogger.Error2(__METHOD__, " Object {", ObjectToString(pcDependent), "} is not embedded in its container {", ObjectToString(pcContainer), "}.", NULL);
		}
		iNumEmbedded = pcContainer->NumEmbedded();

		InitIdentifier(&sIdentifier, pcContainer);
		bResult = WriteIdentifier(&sIdentifier);
		bResult &= WriteInt16((uint16)iNumEmbedded);
		bResult &= WriteInt16((uint16)iEmbeddedIndex);

		if (bResult)
		{
			if (mpcDependentObjects)
			{
				mpcDependentObjects->Add(pcContainer);
			}
		}
		return bResult;
	}
	else
	{
		InitIdentifier(&sIdentifier, NULL);
		bResult = WriteIdentifier(&sIdentifier);
		return bResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The store's schema as a record: laid out as an object's, at its
// reserved index and under its name, its class the schema's own, then
// what CObjectSchema::Write writes.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteSchema(CObjectSchema* pcSchema)
{
	filePos			iStart;
	filePos			iLength;
	CObjectHeader	sHeader;

	iStart = mcFile.GetFilePos();
	ReturnOnFalse(WriteSize((lsize)0));
	ReturnOnFalse(mcFile.WriteInt32(OBJECT_DATA));
	sHeader.CObjectIdentifier::Init(SCHEMA_OBJECT_NAME, SCHEMA_O_INDEX);
	sHeader.mszClassName.Fake(CObjectSchema::StaticClassName());
	sHeader.muiClassType = BCT_ObjectSchema;
	ReturnOnFalse(WriteObjectHeader(&sHeader));
	ReturnOnFalse(pcSchema->Write(this));

	iLength = mcFile.GetFilePos();
	ReturnOnFalse(mcFile.Seek(iStart) && WriteSize((lsize)(iLength - iStart)));
	return mcFile.Seek(iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::InitObjectHeader(CObjectHeader* pcHeader, CBaseObject* pcObject)
{
	const char* szClassName;

	InitIdentifier(pcHeader, pcObject);

	if (pcObject)
	{
		szClassName = pcObject->ClassName();
		pcHeader->mszClassName.Fake(szClassName);
	}
	else
	{
		pcHeader->mszClassName._Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectWriter::InitIdentifier(CObjectIdentifier* pcObjectIdentifier, CBaseObject* pcObject)
{
	OIndex			oi;
	const char*		szObjectName;

	if (pcObject)
	{
		oi = pcObject->GetIndex();

		if (!pcObject->IsNamed())
		{
			pcObjectIdentifier->Init(oi);
		}
		else
		{
			szObjectName = pcObject->GetName();
			pcObjectIdentifier->Init(szObjectName, oi);
		}
	}
	else
	{
		pcObjectIdentifier->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteObjectHeader(CObjectHeader* pcHeader)
{
	ReturnOnFalse(WriteIdentifier(pcHeader));
	if (mpcSchema == NULL)
	{
		return WriteString(pcHeader->mszClassName.Text());
	}
	if (pcHeader->muiClassType > MAX_UINT16)
	{
		return gcLogger.Error2(__METHOD__, " Class [", pcHeader->mszClassName.Text(), "]'s number [", IntToString((int32)pcHeader->muiClassType), "] doesn't fit a record's header.", NULL);
	}
	return WriteInt16((uint16)pcHeader->muiClassType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectWriter::WriteIdentifier(CObjectIdentifier* pcObjectIdentifier)
{
	ReturnOnFalse(WriteInt32(pcObjectIdentifier->miType));

	if (pcObjectIdentifier->miType != OBJECT_POINTER_NULL)
	{
		ReturnOnFalse(WriteInt64(pcObjectIdentifier->moi));

		if (pcObjectIdentifier->miType == OBJECT_POINTER_NAMED)
		{
			ReturnOnFalse(WriteString(pcObjectIdentifier->mszObjectName.Text()));
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CObjectWriter::Write(const void* pvSource, lsize iSize, lsize iCount)
{
	return mcFile.Write(pvSource, iSize, iCount);
}

