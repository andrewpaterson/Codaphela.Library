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
#include "BaseLib/StackMemory.h"
#include "BaseLib/MemoryFile.h"
#include "SerialisedObject.h"
#include "ObjectReader.h"
#include "Objects.h"
#include "HollowObject.h"
#include "Evolver.h"
#include "InternalObjectDeserialiser.h"
#include "ObjectFileGeneral.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInternalObjectDeserialiser::Init(CObjects* pcObjects, CDataConnection* pcDataConnection, CNamedIndexedObjects* pcMemory)
{
	mpcObjects = pcObjects;
	mpcDataConnection = pcDataConnection;
	mpcMemory = pcMemory;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInternalObjectDeserialiser::Kill(void)
{
	mpcDataConnection = NULL;
	mpcMemory = NULL;
	mpcObjects = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::Read(OIndex oi)
{
	CSerialisedObject*	pcSerialised;
	lsize				uiDataSize;
	CRecordMemory		cMemory;
	CBaseObject*		pcBaseObject;
	size				uiForwarders;

	//While the store is evolved, a record of a changed class whose rule hasn't run isn't read, and the run stops.
	if ((mpcObjects->mpcEvolver != NULL) && !mpcObjects->mpcEvolver->AllowsRead(oi))
	{
		return NULL;
	}
	pcSerialised = (CSerialisedObject*)GetRecord(mpcDataConnection, oi, &cMemory, &uiDataSize);
	if (pcSerialised == NULL)
	{
		return NULL;
	}

	uiForwarders = mpcObjects->LoadBegins();
	pcBaseObject = ReadSerialised(pcSerialised, uiDataSize);
	mpcObjects->LoadEnds(uiForwarders);
	cMemory.Kill();
	return pcBaseObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The record of oi, in pcMemory: on its stack when it fits, else in what
// it allocates.  NULL (with pcMemory killed) if the record can't be read.
// The caller kills pcMemory.
//
//////////////////////////////////////////////////////////////////////////
void* CInternalObjectDeserialiser::GetRecord(CDataReader* pcDataReader, OIndex oi, CRecordMemory* pcMemory, lsize* puiDataSize)
{
	void*	pvRecord;

	pvRecord = pcMemory->Init();
	if (!pcDataReader->Get(oi, puiDataSize, pvRecord, pcMemory->GetStackSize()))
	{
		pcMemory->Kill();
		return NULL;
	}
	if (*puiDataSize > pcMemory->GetStackSize())
	{
		pvRecord = pcMemory->Init(*puiDataSize);
		if (!pcDataReader->Get(oi, pvRecord))
		{
			pcMemory->Kill();
			return NULL;
		}
	}
	return pvRecord;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::Read(const char* szObjectName)
{
	OIndex	oi;

	oi = mpcDataConnection->GetIndex(szObjectName);
	if (oi == INVALID_O_INDEX)
	{
		return NULL;
	}
	return Read(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::ReadSerialised(CSerialisedObject* pcSerialised, lsize iSize)
{
	CObjectReader	cReader;
	CBaseObject*	pcBaseObject;
	bool			bResult;
	CMemoryFile		cMemoryFile;

	cMemoryFile.Init(pcSerialised, iSize);
	cMemoryFile.Open(EFM_Read);
	cReader.Init(&cMemoryFile, this);
	cReader.SetStoreObjects(mpcObjects);
	pcBaseObject = cReader.Read();

	if (!pcBaseObject)
	{
		cMemoryFile.Close();
		cReader.Kill();
		cMemoryFile.Kill();
		return NULL;
	}

	bResult = cReader.ReadHeapFroms(pcBaseObject);

	cMemoryFile.Close();
	cReader.Kill();
	cMemoryFile.Kill();

	if (!bResult)
	{
		mpcObjects->ReplaceWithHollow(pcBaseObject);
		return NULL;
	}

	pcBaseObject->SetStored(true);
	return pcBaseObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::AllocateForDeserialisation(CObjectHeader* pcHeader)
{
	if (pcHeader->miType == OBJECT_POINTER_NULL)
	{
		return NULL;
	}
	return mpcObjects->AllocateForInternalDeserialisation(pcHeader->mszClassName.Text(), pcHeader->IsNamed() ? pcHeader->GetName() : "", pcHeader->moi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::GetFromMemory(CObjectIdentifier* pcIdentifier)
{
	OIndex	oiNew;

	if (pcIdentifier->miType == OBJECT_POINTER_ID)
	{
		oiNew = pcIdentifier->moi;
		return mpcMemory->Get(oiNew);
	}
	else if (pcIdentifier->miType == OBJECT_POINTER_NAMED)
	{
		//The name is the identity.  If the named object has been replaced (and so has a new index) resolve to the replacement.
		return mpcMemory->Get(pcIdentifier->GetName());
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The object already in memory (perhaps hollow), or else a hollow for it.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::GetFromMemoryOrAllocateHollow(CObjectIdentifier* pcIdentifier, uint16 uiNumEmbedded)
{
	CBaseObject*	pcObject;

	pcObject = GetFromMemory(pcIdentifier);
	if (pcObject)
	{
		return pcObject;
	}
	return AllocateHollow(pcIdentifier, uiNumEmbedded);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CInternalObjectDeserialiser::AllocateHollow(CObjectIdentifier* pcIdentifier, uint16 uiNumEmbedded)
{
	return mpcObjects->AllocateInternalHollow(pcIdentifier->IsNamed() ? pcIdentifier->GetName() : "", pcIdentifier->moi, uiNumEmbedded);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an object that isn't in memory can't be loaded either: the store
// has neither its index nor its name, and no source has the name.  One the
// evolver is to repoint, at what its object was merged into, isn't missing.
//
//////////////////////////////////////////////////////////////////////////
bool CInternalObjectDeserialiser::IsMissing(CObjectIdentifier* pcIdentifier)
{
	if ((mpcDataConnection == NULL) || mpcDataConnection->HasRecord(pcIdentifier->moi))
	{
		return false;
	}
	if ((mpcObjects->mpcEvolver != NULL) && mpcObjects->mpcEvolver->IsRepointed(pcIdentifier->moi))
	{
		return false;
	}
	if (!pcIdentifier->IsNamed())
	{
		return true;
	}
	return !mpcDataConnection->Contains(pcIdentifier->GetName()) && !mpcObjects->SourcesContain(pcIdentifier->GetName());
}


//////////////////////////////////////////////////////////////////////////
//
// An object the store no longer has: it was destroyed while the holder
// being read was out of memory and wasn't on its list.  The pointer is
// NULL, as a destroy leaves those in memory.
//
//////////////////////////////////////////////////////////////////////////
bool CInternalObjectDeserialiser::AddDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingPtrToBeUpdated, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex, bool* pbMissing)
{
	CBaseObject*	pcObject;

	pcObject = GetFromMemory(pcObjectIdentifier);
	if (pcObject == NULL)
	{
		if (IsMissing(pcObjectIdentifier))
		{
			*pbMissing = true;
			return true;
		}
		pcObject = AllocateHollow(pcObjectIdentifier, uiNumEmbedded);
		if (pcObject == NULL)
		{
			return false;
		}
	}
	return PointTo(pcObject, uiEmbeddedIndex, ppcPtrToBeUpdated, pcObjectContainingPtrToBeUpdated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInternalObjectDeserialiser::AddReverseDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingHeapFrom, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex)
{
	CBaseObject*	pcObject;

	pcObject = GetFromMemoryOrAllocateHollow(pcObjectIdentifier, uiNumEmbedded);
	if (pcObject == NULL)
	{
		return false;
	}
	SafeAssign(ppcPtrToBeUpdated, pcObject);
	return true;
}

