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
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseObject.h"
#include "ObjectFileGeneral.h"
#include "ObjectSchema.h"
#include "UnmanagedField.h"
#include "Evolver.h"
#include "EvolverFields.h"


//////////////////////////////////////////////////////////////////////////
//
// The fields of the record pvRecord, of uiSize bytes, read by pcSchema,
// the schema the store had when it was written: each field's place, each
// block's, and the holders the record lists.  False, logged, if the
// record doesn't read by it.  The record is copied.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::Init(CEvolver* pcEvolver, CObjectSchema* pcSchema, void* pvRecord, lsize uiSize)
{
	lsize	uiObjectLength;
	lsize	uiFromsLength;
	int32	iMagic;
	size	uiPosition;

	InitEmbedded(pcEvolver, this, NULL);
	masHolders.Init();
	mcHeader.Init();
	muiNumEmbedded = 0;
	mcFile.Init();
	mcFile.Open(EFM_ReadWrite_Create);
	mcFile.Write(pvRecord, uiSize, 1);
	mcFile.Seek(0, EFSO_SET);
	mcReader.Init(&mcFile, pcEvolver->GetDependents());
	mcReader.SetSchema(pcSchema);

	if (!mcReader.ReadSize(&uiObjectLength) || !mcReader.ReadInt32(&iMagic) || (iMagic != OBJECT_DATA) || !mcReader.ReadObjectHeader(&mcHeader))
	{
		return gcLogger.Error2(__METHOD__, " A record doesn't start as an object's.", NULL);
	}
	mpcDescription = pcSchema->GetClass(mcHeader.mszClassName.Text());
	if (mpcDescription == NULL)
	{
		return gcLogger.Error2(__METHOD__, " The class [", mcHeader.mszClassName.Text(), "] of record [", IndexToString(mcHeader.moi), "] isn't in the store's schema.", NULL);
	}
	if (!Parse(pcSchema))
	{
		return gcLogger.Error2(__METHOD__, " Record [", IndexToString(mcHeader.moi), "] of class [", mcHeader.mszClassName.Text(), "] doesn't read by the store's schema.", NULL);
	}
	if (mcFile.Tell() != (filePos)uiObjectLength)
	{
		return gcLogger.Error2(__METHOD__, " Record [", IndexToString(mcHeader.moi), "] of class [", mcHeader.mszClassName.Text(), "] is longer than the store's schema reads.", NULL);
	}

	if (!mcReader.ReadSize(&uiFromsLength) || !mcReader.ReadInt32(&iMagic) || (iMagic != OBJECT_FROM_HEAP))
	{
		return gcLogger.Error2(__METHOD__, " Record [", IndexToString(mcHeader.moi), "] has no holders after its fields.", NULL);
	}
	uiPosition = 0;
	ReturnOnFalse(ParseHolders(pcSchema, mpcDescription, &uiPosition));
	muiNumEmbedded = uiPosition;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of an object embedded in pcOutermost's record, of class
// pcDescription, not yet parsed.
//
//////////////////////////////////////////////////////////////////////////
void CEvolverFields::InitEmbedded(CEvolver* pcEvolver, CEvolverFields* pcOutermost, CObjectClassDescription* pcDescription)
{
	mpcEvolver = pcEvolver;
	mpcOutermost = pcOutermost;
	mpcDescription = pcDescription;
	masFields.Init();
	miBlockStart = 0;
	miBlockEnd = 0;
	muiBlockVersion = 0;
	mbBlockTaken = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolverFields::Kill(void)
{
	size			i;
	SEvolverField*	psField;
	SEvolverHolder*	psHolder;

	for (i = 0; i < masFields.NumElements(); i++)
	{
		psField = masFields.Get(i);
		SafeKill(psField->pcEmbedded);
	}
	masFields.Kill();

	if (mpcOutermost == this)
	{
		for (i = 0; i < masHolders.NumElements(); i++)
		{
			psHolder = masHolders.Get(i);
			psHolder->szName.Kill();
		}
		masHolders.Kill();
		mcHeader.Kill();
		mcFile.Close();
		mcReader.Kill();
		mcFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This level's fields, as its old description lists them, then its
// block.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::Parse(CObjectSchema* pcSchema)
{
	CObjectReader*	pcReader;
	CMemoryFile*	pcFile;
	filePos			iStart;
	lsize			uiLength;

	ReturnOnFalse(ParseFields(pcSchema, &mpcDescription->macEmbedded, EFK_Embedded));
	ReturnOnFalse(ParseFields(pcSchema, &mpcDescription->macPointers, EFK_Pointer));
	ReturnOnFalse(ParseFields(pcSchema, &mpcDescription->macPrimitives, EFK_Primitive));
	ReturnOnFalse(ParseFields(pcSchema, &mpcDescription->macUnmanaged, EFK_Unmanaged));

	pcReader = &mpcOutermost->mcReader;
	pcFile = &mpcOutermost->mcFile;
	iStart = pcFile->Tell();
	ReturnOnFalse(pcReader->ReadSize(&uiLength));
	ReturnOnFalse(pcReader->ReadInt32(&muiBlockVersion));
	miBlockStart = pcFile->Tell();
	miBlockEnd = iStart + (filePos)uiLength;
	if ((miBlockEnd < miBlockStart) || (miBlockEnd > (filePos)pcFile->GetBufferSize()))
	{
		return false;
	}
	return pcFile->Seek(miBlockEnd, EFSO_SET);
}


//////////////////////////////////////////////////////////////////////////
//
// A string field passed over, as CChars::WriteString wrote it.
//
//////////////////////////////////////////////////////////////////////////
static bool EvolverSkipString(CObjectReader* pcReader)
{
	CChars	sz;

	//noinspection KillPaths: as CBaseObject::LoadUnmanagedField reads one.  A failed read may leave sz uninitialised, so it
	//isn't killed then; a short read leaks what it allocated (CArrayBlockBase::Read doesn't free it), which is BaseLib's.
	if (!sz.ReadString(pcReader))
	{
		return false;
	}
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of one of the description's lists, each passed over as its
// description says it was written.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::ParseFields(CObjectSchema* pcSchema, CArrayObjectFieldDescription* pasFields, EEvolverFieldKind eKind)
{
	size						i;
	uint32						j;
	SObjectFieldDescription*	psDescription;
	SEvolverField*				psField;
	CObjectClassDescription*	pcEmbeddedClass;
	CEvolverFields*				pcEmbedded;
	CPointerHeader				cHeader;
	CObjectReader*				pcReader;
	CMemoryFile*				pcFile;
	size						uiSize;
	bool						bResult;

	pcReader = &mpcOutermost->mcReader;
	pcFile = &mpcOutermost->mcFile;
	for (i = 0; i < pasFields->NumElements(); i++)
	{
		psDescription = pasFields->Get(i);
		psField = masFields.Add();
		psField->psDescription = psDescription;
		psField->eKind = eKind;
		psField->iStart = pcFile->Tell();
		psField->pcEmbedded = NULL;
		psField->bTaken = false;

		switch (eKind)
		{
		case EFK_Embedded:
			pcEmbeddedClass = pcSchema->GetClass(psDescription->szClass.Text());
			if (pcEmbeddedClass == NULL)
			{
				return gcLogger.Error2(__METHOD__, " The embedded class [", psDescription->szClass.Text(), "] isn't in the store's schema.", NULL);
			}
			pcEmbedded = NewMalloc<CEvolverFields>();
			pcEmbedded->InitEmbedded(mpcEvolver, mpcOutermost, pcEmbeddedClass);
			psField->pcEmbedded = pcEmbedded;
			ReturnOnFalse(pcEmbedded->Parse(pcSchema));
			break;

		case EFK_Pointer:
			bResult = pcReader->ReadPointerHeader(&cHeader);
			cHeader.Kill();
			ReturnOnFalse(bResult);
			break;

		case EFK_Primitive:
			uiSize = EvolverPrimitiveSize(psDescription->szClass.Text());
			if (uiSize == 0)
			{
				return gcLogger.Error2(__METHOD__, " The primitive class [", psDescription->szClass.Text(), "] of field [", psDescription->szName.Text(), "] has no size.", NULL);
			}
			ReturnOnFalse(pcFile->Seek((filePos)uiSize, EFSO_CURRENT));
			break;

		case EFK_Unmanaged:
			if ((psDescription->eType == PT_String) || (psDescription->eType == PT_StringImmutable))
			{
				for (j = 0; j < psDescription->uiLength; j++)
				{
					ReturnOnFalse(EvolverSkipString(pcReader));
				}
			}
			else if (UnmanagedTypeIsWritten(psDescription->eType))
			{
				ReturnOnFalse(pcFile->Seek((filePos)psDescription->uiElementSize * (filePos)psDescription->uiLength, EFSO_CURRENT));
			}
			break;
		}
		psField->iEnd = pcFile->Tell();
		if (psField->iEnd > (filePos)pcFile->GetBufferSize())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The holders the record lists, each embedded object's (at any depth)
// before its container's, counted in *puiPosition in that order.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::ParseHolders(CObjectSchema* pcSchema, CObjectClassDescription* pcDescription, size* puiPosition)
{
	size						i;
	size						uiNumHolders;
	size						uiPosition;
	CObjectClassDescription*	pcEmbeddedClass;
	CPointerHeader				cHeader;
	SEvolverHolder*				psHolder;

	for (i = 0; i < pcDescription->macEmbedded.NumElements(); i++)
	{
		pcEmbeddedClass = pcSchema->GetClass(pcDescription->macEmbedded.Get(i)->szClass.Text());
		if (pcEmbeddedClass == NULL)
		{
			return false;
		}
		ReturnOnFalse(ParseHolders(pcSchema, pcEmbeddedClass, puiPosition));
	}

	uiPosition = *puiPosition;
	(*puiPosition)++;
	if (!mcReader.ReadSize(&uiNumHolders))
	{
		return gcLogger.Error2(__METHOD__, " Record [", IndexToString(mcHeader.moi), "]'s holders don't read.", NULL);
	}
	for (i = 0; i < uiNumHolders; i++)
	{
		if (!mcReader.ReadPointerHeader(&cHeader))
		{
			return gcLogger.Error2(__METHOD__, " Record [", IndexToString(mcHeader.moi), "]'s holders don't read.", NULL);
		}
		if (cHeader.miType != OBJECT_POINTER_NULL)
		{
			psHolder = masHolders.Add();
			psHolder->uiPosition = uiPosition;
			psHolder->iType = cHeader.miType;
			psHolder->oi = cHeader.moi;
			psHolder->szName.Init(cHeader.mszObjectName.Text());
			psHolder->uiNumEmbedded = cHeader.muiNumEmbedded;
			psHolder->uiEmbeddedIndex = cHeader.muiEmbeddedIndex;
		}
		cHeader.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The record's class, as the old schema names it (after the evolver's
// renames).
//
//////////////////////////////////////////////////////////////////////////
const char* CEvolverFields::GetClassName(void)
{
	return mpcDescription->mszName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolverFields::GetIndex(void)
{
	return mpcOutermost->mcHeader.moi;
}


//////////////////////////////////////////////////////////////////////////
//
// The record's name, empty if it is unnamed.
//
//////////////////////////////////////////////////////////////////////////
const char* CEvolverFields::GetName(void)
{
	if (mpcOutermost->mcHeader.IsNamed())
	{
		return mpcOutermost->mcHeader.GetName();
	}
	return "";
}


//////////////////////////////////////////////////////////////////////////
//
// The field named szName still in the map (declared by szDeclaringClass
// if that isn't NULL); with bTakenToo, one the evolver copied across too.
//
//////////////////////////////////////////////////////////////////////////
SEvolverField* CEvolverFields::Find(const char* szName, const char* szDeclaringClass, bool bTakenToo)
{
	size			i;
	SEvolverField*	psField;

	for (i = 0; i < masFields.NumElements(); i++)
	{
		psField = masFields.Get(i);
		if ((bTakenToo || !psField->bTaken) && psField->psDescription->szName.Equals(szName))
		{
			if ((szDeclaringClass == NULL) || psField->psDescription->szDeclaringClass.Equals(szDeclaringClass))
			{
				return psField;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The field still in the map that the field psNow of the class as it is
// now takes its value from: named szOldName (psNow's own name, or what
// a field rename says it was), declared by the same class and of the same
// type.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
SEvolverField* CEvolverFields::Find(SObjectFieldDescription* psNow, const char* szOldName)
{
	size						i;
	SEvolverField*				psField;
	SObjectFieldDescription*	psOld;

	for (i = 0; i < masFields.NumElements(); i++)
	{
		psField = masFields.Get(i);
		psOld = psField->psDescription;
		if (!psField->bTaken && psOld->szName.Equals(szOldName) && psOld->szDeclaringClass.Equals(psNow->szDeclaringClass) &&
			psOld->szClass.Equals(psNow->szClass) && (psOld->eType == psNow->eType) && (psOld->uiElementSize == psNow->uiElementSize) && (psOld->uiLength == psNow->uiLength))
		{
			return psField;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The record's reader, at iPosition.
//
//////////////////////////////////////////////////////////////////////////
CObjectReader* CEvolverFields::SeekTo(filePos iPosition)
{
	mpcOutermost->mcFile.Seek(iPosition, EFSO_SET);
	return &mpcOutermost->mcReader;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::FailNoField(const char* szName)
{
	return gcLogger.Error2(__METHOD__, " The old fields of class [", GetClassName(), "] have no field [", szName, "] of that kind left: it was never there, or the evolver copied it across to the object.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field named szName is still in the map.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::Contains(const char* szName, const char* szDeclaringClass)
{
	return Find(szName, szDeclaringClass, false) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The old fields of the object embedded as szName, NULL (logged) if
// there is no such embedded field left in the map.
//
//////////////////////////////////////////////////////////////////////////
CEvolverFields* CEvolverFields::GetEmbedded(const char* szName, const char* szDeclaringClass)
{
	SEvolverField*	psField;

	psField = Find(szName, szDeclaringClass, false);
	if ((psField == NULL) || (psField->eKind != EFK_Embedded))
	{
		FailNoField(szName);
		return NULL;
	}
	return psField->pcEmbedded;
}


//////////////////////////////////////////////////////////////////////////
//
// The object the old pointer field szName pointed into, as a pointer on
// the stack: a hollow if it isn't in memory, loaded only when it is
// followed.  NULL if it was NULL, or (logged) if there is no such
// pointer field left.
//
//////////////////////////////////////////////////////////////////////////
CPointer CEvolverFields::GetPointer(const char* szName, const char* szDeclaringClass)
{
	SEvolverField*		psField;
	CPointerHeader		cHeader;
	CPointer			pObject;
	CEmbeddedObject*	pcEmbedded;

	psField = Find(szName, szDeclaringClass, false);
	if ((psField == NULL) || (psField->eKind != EFK_Pointer))
	{
		FailNoField(szName);
		return pObject;
	}
	if (!SeekTo(psField->iStart)->ReadPointerHeader(&cHeader))
	{
		gcLogger.Error2(__METHOD__, " The old pointer [", szName, "] of class [", GetClassName(), "] doesn't read.", NULL);
		return pObject;
	}
	if (cHeader.miType != OBJECT_POINTER_NULL)
	{
		pcEmbedded = mpcEvolver->Resolve(&cHeader);
		pObject = pcEmbedded;
	}
	cHeader.Kill();
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The old field szName, a primitive or an unmanaged field written as its
// bytes, if it is uiSize bytes on disk.  NULL (logged) if there is no
// such field left or it is another size.
//
//////////////////////////////////////////////////////////////////////////
SEvolverField* CEvolverFields::FindData(const char* szName, size uiSize, const char* szDeclaringClass)
{
	SEvolverField*	psField;
	size			uiFieldSize;

	psField = Find(szName, szDeclaringClass, false);
	if ((psField == NULL) || (psField->eKind == EFK_Embedded) || (psField->eKind == EFK_Pointer))
	{
		FailNoField(szName);
		return NULL;
	}
	uiFieldSize = (size)(psField->iEnd - psField->iStart);
	if (uiFieldSize != uiSize)
	{
		gcLogger.Error2(__METHOD__, " The old field [", szName, "] of class [", GetClassName(), "] is [", SizeToString(uiFieldSize), "] bytes, not [", SizeToString(uiSize), "].", NULL);
		return NULL;
	}
	return psField;
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes of the old field szName as they are on disk, the same on
// every build: 4 for an int or a plain enum, 8 for a size.  All uiSize of
// them go into pvData.  False (logged) if there is no such field left or
// it isn't uiSize bytes.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetData(const char* szName, void* pvData, size uiSize, const char* szDeclaringClass)
{
	SEvolverField*	psField;
	char*			pcRecord;

	psField = FindData(szName, uiSize, szDeclaringClass);
	if (psField == NULL)
	{
		return false;
	}
	pcRecord = (char*)mpcOutermost->mcFile.GetBufferPointer();
	memcpy(pvData, &pcRecord[psField->iStart], uiSize);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The number the old field szName holds in uiDiskSize bytes, as the
// uiSize bytes this build has it in.  False (logged) if there is no such
// field left, or its value is too big for this build.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetNumber(const char* szName, void* pvData, size uiSize, size uiDiskSize, EUnmanagedDisk eDisk, const char* szDeclaringClass)
{
	SEvolverField*	psField;
	bool			bTooBig;

	psField = FindData(szName, uiDiskSize, szDeclaringClass);
	if (psField == NULL)
	{
		return false;
	}
	if (!ReadUnmanagedElements(SeekTo(psField->iStart), pvData, uiSize, uiDiskSize, eDisk, 1, &bTooBig))
	{
		return gcLogger.Error2(__METHOD__, " The old field [", szName, "] of class [", GetClassName(), bTooBig ? "] holds a value too big for this build." : "] doesn't read.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetInt32(const char* szName, int32* pi, const char* szDeclaringClass)
{
	return GetData(szName, pi, sizeof(int32), szDeclaringClass);
}


//////////////////////////////////////////////////////////////////////////
//
// An old int, or a plain enum, which is 4 bytes on disk.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetSInt(const char* szName, int* pi, const char* szDeclaringClass)
{
	return GetNumber(szName, pi, sizeof(int), sizeof(int32), UD_Signed, szDeclaringClass);
}


//////////////////////////////////////////////////////////////////////////
//
// An old size, which is 8 bytes on disk, where MAX_SIZE is all ones.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetSize(const char* szName, size* pui, const char* szDeclaringClass)
{
	return GetNumber(szName, pui, sizeof(size), sizeof(uint64), UD_Size, szDeclaringClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The old unmanaged string field szName (its first, if it is an array of
// them) into psz, which this initialises.  False (logged) if there is no
// such field left; psz is then not initialised.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::GetString(const char* szName, CChars* psz, const char* szDeclaringClass)
{
	SEvolverField*	psField;

	psField = Find(szName, szDeclaringClass, false);
	if ((psField == NULL) || (psField->eKind != EFK_Unmanaged) || ((psField->psDescription->eType != PT_String) && (psField->psDescription->eType != PT_StringImmutable)))
	{
		return FailNoField(szName);
	}
	return psz->ReadString(SeekTo(psField->iStart));
}


//////////////////////////////////////////////////////////////////////////
//
// The length of what the class's Save wrote, its block's length and
// version not counted.
//
//////////////////////////////////////////////////////////////////////////
size CEvolverFields::BlockSize(void)
{
	return (size)(miBlockEnd - miBlockStart);
}


//////////////////////////////////////////////////////////////////////////
//
// The version the block was written as (CBaseObject::SaveVersion as it
// was).
//
//////////////////////////////////////////////////////////////////////////
uint32 CEvolverFields::BlockVersion(void)
{
	return muiBlockVersion;
}


//////////////////////////////////////////////////////////////////////////
//
// The record's reader at the start of the block, its block version the
// block's, for a rule's own reading of an old block.  The block counts
// as read.
//
//////////////////////////////////////////////////////////////////////////
CObjectReader* CEvolverFields::ReadBlock(void)
{
	CObjectReader*	pcReader;

	mbBlockTaken = true;
	pcReader = SeekTo(miBlockStart);
	pcReader->SetBlockVersion(muiBlockVersion);
	return pcReader;
}


//////////////////////////////////////////////////////////////////////////
//
// The block given to pcObject's own Load, as when the object is loaded:
// for a block whose version is what the class saves now.  False if Load
// fails.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::LoadBlock(CBaseObject* pcObject)
{
	CObjectReader*	pcReader;
	uint32			uiOuterVersion;
	bool			bResult;

	if (muiBlockVersion != pcObject->SaveVersion())
	{
		return gcLogger.Error2(__METHOD__, " The old block of class [", GetClassName(), "] was written as version [", IntToString((int32)muiBlockVersion), "], which class [", pcObject->ClassName(), "] doesn't save now: its rule reads it.", NULL);
	}
	pcReader = SeekTo(miBlockStart);
	mbBlockTaken = true;
	uiOuterVersion = pcReader->SetBlockVersion(muiBlockVersion);
	bResult = pcObject->Load(pcReader);
	pcReader->SetBlockVersion(uiOuterVersion);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The block is left unread on purpose: what it held is no longer kept.
//
//////////////////////////////////////////////////////////////////////////
void CEvolverFields::DropBlock(void)
{
	mbBlockTaken = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a block of this object, or of an object embedded in it at any
// depth, holds something that wasn't read, loaded or dropped.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolverFields::IsBlockLeft(void)
{
	size			i;
	SEvolverField*	psField;

	if ((BlockSize() > 0) && !mbBlockTaken)
	{
		return true;
	}
	for (i = 0; i < masFields.NumElements(); i++)
	{
		psField = masFields.Get(i);
		if ((psField->pcEmbedded != NULL) && psField->pcEmbedded->IsBlockLeft())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CEvolverFields::NumHolders(void)
{
	return mpcOutermost->masHolders.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SEvolverHolder* CEvolverFields::GetHolder(size uiIndex)
{
	return mpcOutermost->masHolders.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The record's object and every object embedded in it, at any depth, as
// it was written.
//
//////////////////////////////////////////////////////////////////////////
size CEvolverFields::NumEmbedded(void)
{
	return mpcOutermost->muiNumEmbedded;
}


//////////////////////////////////////////////////////////////////////////
//
// How many bytes a primitive object of the class szClassName writes
// (Primitive.h's Save), 0 for a class that isn't one.
//
//////////////////////////////////////////////////////////////////////////
size EvolverPrimitiveSize(const char* szClassName)
{
	if ((StringCompare(szClassName, "Int8") == 0) || (StringCompare(szClassName, "UInt8") == 0) || (StringCompare(szClassName, "Char8") == 0))
	{
		return 1;
	}
	if (StringCompare(szClassName, "Bool") == 0)
	{
		return sizeof(bool);
	}
	if ((StringCompare(szClassName, "Int16") == 0) || (StringCompare(szClassName, "UInt16") == 0) || (StringCompare(szClassName, "Char16") == 0))
	{
		return 2;
	}
	if ((StringCompare(szClassName, "Int32") == 0) || (StringCompare(szClassName, "UInt32") == 0) || (StringCompare(szClassName, "Float32") == 0))
	{
		return 4;
	}
	if ((StringCompare(szClassName, "Int64") == 0) || (StringCompare(szClassName, "UInt64") == 0) || (StringCompare(szClassName, "Float64") == 0))
	{
		return 8;
	}
	return 0;
}
