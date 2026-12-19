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
#include "BaseLib/CharsImmutable.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "Null.h"
#include "ObjectFileGeneral.h"
#include "ObjectHeader.h"
#include "Objects.h"
#include "ExternalObjectDeserialiser.h"
#include "ObjectReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::Init(CAbstractFile* pcFile, CDependentReadObjects* pcDependents)
{
	mpcDependents = pcDependents;
	mpcDescriptions = NULL;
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
// The field descriptions of the file the object's from, which an object
// written with them is read by; NULL, the default, for a file without.
//
//////////////////////////////////////////////////////////////////////////
void CObjectReader::SetDescriptions(CObjectDescriptions* pcDescriptions)
{
	mpcDescriptions = pcDescriptions;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::IsDescribed(void) const
{
	return mpcDescriptions != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjectDescriptions* CObjectReader::GetDescriptions(void)
{
	return mpcDescriptions;
}


//////////////////////////////////////////////////////////////////////////
//
// The version the class gave the block being read when it wrote it (see
// CBaseObject::SaveVersion), for its Load to read it as that version.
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
// What's left of the block is passed over: a Load that reads less of it
// than was written (an older class's) is read all the same.  Reading past
// it fails.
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
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipBlock(void)
{
	filePos	iEnd;
	uint32	uiOuterVersion;

	ReturnOnFalse(BeginBlock(&iEnd, &uiOuterVersion));
	muiBlockVersion = uiOuterVersion;
	return mcFile.Seek(iEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// An object, or an embedded one, of a class described as pcDescription,
// passed over: a field a class has lost that holds an object.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipDescribed(CObjectClassDescription* pcDescription)
{
	size						i;
	SObjectFieldDescription*	psField;
	CObjectClassDescription*	pcEmbedded;

	for (i = 0; i < pcDescription->macEmbedded.NumElements(); i++)
	{
		psField = pcDescription->macEmbedded.Get(i);
		pcEmbedded = mpcDescriptions->Get(psField->szClass.Text());
		if (pcEmbedded == NULL)
		{
			return gcLogger.Error2(__METHOD__, " No field descriptions of embedded class [", psField->szClass.Text(), "].", NULL);
		}
		ReturnOnFalse(SkipDescribed(pcEmbedded));
	}
	for (i = 0; i < pcDescription->macPointers.NumElements(); i++)
	{
		ReturnOnFalse(SkipPointer());
	}
	for (i = 0; i < pcDescription->macPrimitives.NumElements(); i++)
	{
		ReturnOnFalse(SkipPrimitive(pcDescription->macPrimitives.Get(i)->szClass.Text()));
	}
	for (i = 0; i < pcDescription->macUnmanaged.NumElements(); i++)
	{
		ReturnOnFalse(SkipUnmanaged(pcDescription->macUnmanaged.Get(i)));
	}
	return SkipBlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer, read and not followed: what it pointed to isn't read for it.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipPointer(void)
{
	CPointerHeader	cHeader;
	bool			bResult;

	bResult = ReadPointerHeader(&cHeader);
	cHeader.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A primitive of the class named, read as that class reads one and let
// go.  The primitives are numbers, eight bytes at most.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipPrimitive(const char* szClassName)
{
	SDataIO*	psIO;
	int64		aiValue[2];

	psIO = gcDataTypesIO.GetIO(szClassName);
	if (psIO == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Can't read a primitive of class [", szClassName, "].", NULL);
	}
	return (((SDataTypeIO*)aiValue)->*(psIO->fReader))(this);
}


//////////////////////////////////////////////////////////////////////////
//
// An unmanaged field as CBaseObject::SaveUnmanagedField wrote it, passed
// over.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::SkipUnmanaged(SObjectFieldDescription* psField)
{
	size			i;
	CChars			sz;
	CCharsImmutable	szImmutable;
	bool			bResult;

	bResult = true;
	switch (psField->eType)
	{
	case PT_String:
		for (i = 0; bResult && (i < psField->uiLength); i++)
		{
			bResult = sz.ReadString(this);
			sz.Kill();
		}
		return bResult;
	case PT_StringImmutable:
		for (i = 0; bResult && (i < psField->uiLength); i++)
		{
			bResult = szImmutable.ReadString(this);
			szImmutable.Kill();
		}
		return bResult;
	default:
		if (!UnmanagedTypeIsWritten(psField->eType))
		{
			return true;
		}
		return mcFile.Seek(mcFile.GetFilePos() + (filePos)psField->uiLength * (filePos)psField->uiElementSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index of an object's class among the file's descriptions, which
// follows its header; -1 if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
int32 CObjectReader::ReadDescriptionIndex(void)
{
	int32	iIndex;

	if (!mcFile.ReadInt32(&iIndex))
	{
		return -1;
	}
	return iIndex;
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
		bResult = (iMagic == OBJECT_DATA) || ((iMagic == OBJECT_DATA_DESCRIBED) && IsDescribed());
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

	pcDescription = NULL;
	if (iMagic == OBJECT_DATA_DESCRIBED)
	{
		pcDescription = mpcDescriptions->Get(ReadDescriptionIndex());
		if ((pcDescription == NULL) || !pcDescription->mszName.Equals(sHeader.mszClassName))
		{
			LogHeaderError(__METHOD__, " Could not find the field descriptions of serialised object [", &sHeader, "].");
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

	if (pcDescription)
	{
		bResult = pcObject->LoadDescribed(this, pcDescription);
	}
	else
	{
		bResult = pcObject->LoadManaged(this);
	}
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
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadObjectHeader(CObjectHeader* pcObjectHeader)
{
	pcObjectHeader->Init();
	ReturnOnFalse(ReadIdentifier(pcObjectHeader));
	ReturnOnFalse(pcObjectHeader->mszClassName.ReadChars(this));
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
// into (an array's element) needn't be cleared already.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectReader::ReadDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining)
{
	CPointerHeader	cHeader;
	bool			bResult;

	*ppcObjectPtr = NULL;
	bResult = ReadPointerHeader(&cHeader);
	if (bResult && (cHeader.miType != OBJECT_POINTER_NULL))
	{
		bResult = mpcDependents->AddDependent(&cHeader, ppcObjectPtr, pcContaining, cHeader.muiNumEmbedded, cHeader.muiEmbeddedIndex);
	}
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

