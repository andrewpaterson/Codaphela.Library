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
#include "BaseLib/Logger.h"
#include "BaseLib/BinaryHeap.h"
#include "BaseLib/MemoryFile.h"
#include "Objects.h"
#include "ObjectReader.h"
#include "ExternalObjectDeserialiser.h"
#include "ObjectFileGeneral.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectDeserialiser::Init(CExternalObjectReader* pcReader, bool bNamedHollows, CObjects* pcObjects)
{
	mcIndexRemap.Init();
	mcNewIndices.Init();
	mcReadObjects.Init();
	mcReadObjectPositions.Init();
	maoiUnread.Init();
	mcPointers.Init();
	mpcReader = pcReader;
	mpcObjects = pcObjects;
	mpcMemory = pcObjects->GetMemory();
	mbNamedHollows = bNamedHollows;
	mcSchema.Init();
	mbDescribed = false;
	mbRefused = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectDeserialiser::Kill(void)
{
	size					i;
	CDependentReadObject*	pcDependent;
	size					uiReadObjects;

	mpcObjects = NULL;
	mpcMemory = NULL;

	mcIndexRemap.Kill();
	mcNewIndices.Kill();
	mcPointers.Kill();

	uiReadObjects = mcReadObjects.NumElements();
	for (i = 0; i < uiReadObjects; i++)
	{
		pcDependent = mcReadObjects.Get(i);
		pcDependent->Kill();
	}
	mcReadObjects.Kill();
	mcReadObjectPositions.Kill();
	maoiUnread.Kill();
	mcSchema.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file last read was refused before anything in it was: a
// class it holds isn't as it was written with, it is of another schema,
// major version or build, or, of a reader whose files hold a schema, it
// holds none (CObjects::CheckFileSchema).
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::IsRefused(void) const
{
	return mbRefused;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads szObjectName and everything it points to.  The reader is ended
// whether or not that worked.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CExternalObjectDeserialiser::Read(const char* szObjectName)
{
	CBaseObject*	pvObject;
	size			uiForwarders;

	if (!mpcReader->Begin())
	{
		return NULL;
	}
	mbDescribed = mpcReader->HoldsSchema();
	mbRefused = false;
	if (mbDescribed)
	{
		mcSchema.Kill();
		mcSchema.Init();
		if (!mpcReader->ReadSchema(&mcSchema))
		{
			gcLogger.Error2(__METHOD__, " The file of [", szObjectName, "] can't be read: it holds no schema that can be read.", NULL);
			mbRefused = true;
		}
		else if (!mpcObjects->CheckFileSchema(&mcSchema))
		{
			mbRefused = true;
		}
		if (mbRefused)
		{
			//None of its objects is read.
			mpcReader->End();
			return NULL;
		}
	}

	uiForwarders = mpcObjects->LoadBegins();
	pvObject = ReadObjectAndDependents(szObjectName);
	mpcObjects->LoadEnds(uiForwarders);
	if (!mpcReader->End())
	{
		//What was read is in memory already: it's still the result.
		gcLogger.Error2(__METHOD__, " Could not end reading [", szObjectName, "].", NULL);
	}
	return pvObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CExternalObjectDeserialiser::ReadObjectAndDependents(const char* szObjectName)
{
	CBaseObject*		pvObject;
	CSerialisedObject*	pcSerialised;

	pcSerialised = mpcReader->Read(szObjectName);
	if (!pcSerialised)
	{
		return NULL;
	}

	pvObject = ReadSerialised(pcSerialised);
	gcSystemAllocator.Free(pcSerialised);
	if (pvObject == NULL)
	{
		return NULL;
	}

	if (!ReadDependentObjects())
	{
		return NULL;
	}
	return pvObject;
}



//////////////////////////////////////////////////////////////////////////
//
// Reads what the objects read point to, and what those point to, until
// there's nothing left.  With named hollows named objects aren't read.
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::ReadDependentObjects(void)
{
	CDependentReadObject*	pcDependent;

	for (pcDependent = GetUnread(); pcDependent != NULL; pcDependent = GetUnread())
	{
		if (mbNamedHollows && !pcDependent->IsIndexed())
		{
			Mark(pcDependent->GetOldIndex());
		}
		else if (!ReadUnread(pcDependent))
		{
			return false;
		}
	}
	return AddHeapFromPointersAndCreateHollowObjects();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::ReadUnread(CDependentReadObject* pcDependent)
{
	CSerialisedObject*	pcSerialised;
	const char*			szObjectName;
	CBaseObject*		pcObject;
	OIndex				oiOld;

	oiOld = pcDependent->GetOldIndex();
	if (pcDependent->IsNamed())
	{
		szObjectName = pcDependent->GetName();
		pcSerialised = mpcReader->Read(szObjectName);
		if (pcSerialised == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Could not read object named [", szObjectName, "] that another object points to.", NULL);
		}
	}
	else
	{
		pcSerialised = mpcReader->Read(oiOld);
		if (pcSerialised == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Could not read object with index [", IndexToString(oiOld), "] that another object points to.", NULL);
		}
	}

	if (oiOld != pcSerialised->GetIndex())
	{
		gcLogger.Error2(__METHOD__, " Object read for index [", IndexToString(oiOld), "] has index [", IndexToString(pcSerialised->GetIndex()), "].", NULL);
		gcSystemAllocator.Free(pcSerialised);
		return false;
	}

	pcObject = ReadSerialised(pcSerialised);
	gcSystemAllocator.Free(pcSerialised);
	return pcObject != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CExternalObjectDeserialiser::ReadSerialised(CSerialisedObject* pcSerialised)
{
	CObjectReader	cReader;
	CBaseObject*	pvObject;
	OIndex			oiNew;
	OIndex			oiOld;
	CMemoryFile		cMemoryFile;
	lsize			uiLength;

	oiOld = pcSerialised->GetIndex();

	uiLength = pcSerialised->GetLength();
	cMemoryFile.Init(pcSerialised, uiLength);
	cMemoryFile.Open(EFM_Read);
	cReader.Init(&cMemoryFile, this);
	if (mbDescribed)
	{
		cReader.SetFileSchema(&mcSchema);
	}

	pvObject = cReader.Read();

	cMemoryFile.Close();
	cReader.Kill();
	cMemoryFile.Kill();

	if (pvObject)
	{
		//Read objects are new to the database (the object reader marks them clean, as if loaded from it).
		pvObject->SetDirty(true);
		Mark(oiOld);

		oiNew = pvObject->GetIndex();
		AddIndexRemap(oiNew, oiOld);
	}

	return pvObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::Mark(OIndex oi)
{
	CDependentReadObject* pcDependent;

	pcDependent = GetObject(oi);
	if (!pcDependent)
	{
		return false;
	}

	pcDependent->SetRead();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The object found with (old) index oi, NULL if none was.
//
//////////////////////////////////////////////////////////////////////////
CDependentReadObject* CExternalObjectDeserialiser::GetObject(OIndex oi)
{
	int64*	piPosition;

	piPosition = mcReadObjectPositions.Get(oi);
	if (piPosition == NULL)
	{
		return NULL;
	}
	return mcReadObjects.Get((size)*piPosition);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CExternalObjectDeserialiser::NumPointers(void) const
{
	return mcPointers.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CDependentReadPointer* CExternalObjectDeserialiser::GetPointer(size iIndex)
{
	return mcPointers.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CExternalObjectDeserialiser::NumObjects(void) const
{
	return mcReadObjects.NumElements();
}



//////////////////////////////////////////////////////////////////////////
//
// The index the object read with (old) index oiOld was given,
// INVALID_O_INDEX if it hasn't been read.
//
//////////////////////////////////////////////////////////////////////////
OIndex CExternalObjectDeserialiser::GetNewIndexFromOld(OIndex oiOld)
{
	int64*	poiNew;

	poiNew = mcNewIndices.Get(oiOld);
	if (poiNew == NULL)
	{
		return INVALID_O_INDEX;
	}
	return *poiNew;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectDeserialiser::AddIndexRemap(OIndex oiNew, OIndex oiOld)
{
	CIndexNewOld* pcNewOld;

	pcNewOld = mcIndexRemap.Add();
	pcNewOld->Init(oiNew, oiOld);
	mcNewIndices.Put(oiOld, &oiNew);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayIndexNewOld* CExternalObjectDeserialiser::GetArrayIndexNewOld(void)
{
	return &mcIndexRemap;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::AddHeapFromPointersAndCreateHollowObjects(void)
{
	CDependentReadPointer*	pcDependentReadPointer;
	size					i;
	size					iNum;

	iNum = NumPointers();
	for (i = 0; i < iNum; i++)
	{
		pcDependentReadPointer = GetPointer(i);
		if (!AddHeapFromPointersAndCreateHollowObject(pcDependentReadPointer))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Points the pointer that was read at the object it pointed to, now it has
// been read (or, for a named object not read, a hollow for it).
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::AddHeapFromPointersAndCreateHollowObject(CDependentReadPointer* pcDependentReadPointer)
{
	OIndex					oiOld;
	OIndex					oiNew;
	CBaseObject*			pcBaseObject;
	CDependentReadObject*	pcDependentReadObject;

	oiOld = pcDependentReadPointer->moiPointedTo;
	oiNew = GetNewIndexFromOld(oiOld);
	pcBaseObject = NULL;
	if (oiNew != INVALID_O_INDEX)
	{
		pcBaseObject = mpcMemory->Get(oiNew);
	}

	if (pcBaseObject == NULL)
	{
		pcDependentReadObject = GetObject(oiOld);
		if (pcDependentReadObject == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Pointer to object with index [", IndexToString(oiOld), "] that was never found.", NULL);
		}
		if (pcDependentReadObject->miType != OBJECT_POINTER_NAMED)
		{
			return gcLogger.Error2(__METHOD__, " Object with index [", IndexToString(oiOld), "] was not read.", NULL);
		}
		pcBaseObject = mpcObjects->GetNamedOrAllocateHollow(pcDependentReadObject->mszObjectName.Text(), pcDependentReadPointer->muiNumEmbedded);
		if (pcBaseObject == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Could not get or allocate object named [", pcDependentReadObject->mszObjectName.Text(), "].", NULL);
		}
		AddIndexRemap(pcBaseObject->GetIndex(), oiOld);
	}

	return PointTo(pcBaseObject, pcDependentReadPointer->muiEmbeddedIndex, pcDependentReadPointer->mppcPointedFrom, pcDependentReadPointer->mpcContaining);
}



//////////////////////////////////////////////////////////////////////////
//
// A named object replaces the one with its name (in memory or the
// database), keeping its index.  An unnamed one gets a new index.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CExternalObjectDeserialiser::AllocateForDeserialisation(CObjectHeader* pcHeader)
{
	char*	szClassName;

	if (pcHeader->miType == OBJECT_POINTER_NULL)
	{
		return NULL;
	}

	szClassName = pcHeader->mszClassName.Text();
	if (pcHeader->IsNamed())
	{
		return mpcObjects->AllocateReplacingNamed(szClassName, pcHeader->GetName());
	}
	return mpcObjects->AllocateUninitialisedByClassNameAndAddIntoMemory(szClassName, "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::AddDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingPtrToBeUpdated, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex, bool* pbMissing)
{
	CDependentReadObject	cDependent;
	CDependentReadPointer*	pcPointer;
	bool					bNameExistsInDatabase;
	int64					lliPosition;

	//Dependents are found by the index they were written with.  Only an object in no Objects has none.
	if (pcObjectIdentifier->moi == INVALID_O_INDEX)
	{
		return gcLogger.Error2(__METHOD__, " Pointed to object [", pcObjectIdentifier->GetName(), "] was written without an index.", NULL);
	}

	cDependent.Init(pcObjectIdentifier);

	if (!mcReadObjectPositions.HasKey(pcObjectIdentifier->moi))
	{
		if (pcObjectIdentifier->IsNamed())
		{
			bNameExistsInDatabase = mpcObjects->Contains(pcObjectIdentifier->mszObjectName.Text());
			if (bNameExistsInDatabase)
			{
				cDependent.SetExisting();
			}
		}

		lliPosition = (int64)mcReadObjects.NumElements();
		mcReadObjectPositions.Put(pcObjectIdentifier->moi, &lliPosition);
		PushUnread(pcObjectIdentifier->moi);
		mcReadObjects.Add(&cDependent);
	}
	else
	{
		cDependent.Kill();
	}

	pcPointer = mcPointers.Add();
	pcPointer->Init(ppcPtrToBeUpdated, pcObjectContainingPtrToBeUpdated, pcObjectIdentifier->moi, uiNumEmbedded, uiEmbeddedIndex);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CExternalObjectDeserialiser::AddReverseDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingHeapFrom, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The unread object with the smallest old index, NULL if all are read: the
// objects read are given new indices in the order of their old ones.
//
//////////////////////////////////////////////////////////////////////////
CDependentReadObject* CExternalObjectDeserialiser::GetUnread(void)
{
	CDependentReadObject*	pcDependent;

	while (maoiUnread.NumElements() > 0)
	{
		pcDependent = GetObject(PopUnread());
		if (!pcDependent->IsRead())
		{
			return pcDependent;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool OIndexLess(OIndex* poiLeft, OIndex* poiRight)
{
	return *poiLeft < *poiRight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CExternalObjectDeserialiser::PushUnread(OIndex oi)
{
	BinaryHeapPush(&maoiUnread, &oi, OIndexLess);
}


//////////////////////////////////////////////////////////////////////////
//
// The smallest old index.  There must be one.
//
//////////////////////////////////////////////////////////////////////////
OIndex CExternalObjectDeserialiser::PopUnread(void)
{
	OIndex	oiSmallest;

	BinaryHeapPop(&maoiUnread, &oiSmallest, OIndexLess);
	return oiSmallest;
}


