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
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StackMemory.h"
#include "BaseLib/DataConnection.h"
#include "BaseLib/Timer.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/TransientSequence.h"
#include "BaseObject.h"
#include "InternalObjectSerialiser.h"
#include "InternalObjectDeserialiser.h"
#include "ObjectSource.h"
#include "ObjectRemapFrom.h"
#include "ObjectReader.h"
#include "ObjectWriter.h"
#include "BaseLib/MemoryFile.h"
#include "HollowObject.h"
#include "HollowEmbeddedObject.h"
#include "FreeObjects.h"
#include "StackPointers.h"
#include "KillOrderCalculator.h"
#include "Objects.h"
#include "ObjectsLock.h"
#include "ObjectsThreads.h"


CObjects	gcObjects;
bool		gbObjects = false;
size		guiObjectsForwarders = 0;
#if !defined(__LIBC65__) || defined(__HCP65_THREADS__)
OBJECTS_PER_THREAD CObjects*	gpcObjectsOwn = NULL;
#endif // !__LIBC65__ || __HCP65_THREADS__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LogObjectAllocation(CBaseObject* pcObject, const char* szMethod)
{
#ifdef DEBUG_OBJECT_ALLOCATION
#ifdef _DEBUG
	char*	szClass;
	char*	szName;
	char*	szIndex;
	char*	szAddress;

	if (pcObject != NULL)
	{
		szClass = pcObject->ClassName();
		szIndex = IndexToString(pcObject->GetIndex());
		szName = pcObject->GetName();
		szAddress = PointerToString(pcObject);
		gcLogger.Debug2(szMethod, " Allocate [", szClass, ": ", szIndex, " ", szName, " (", szAddress, ")]", NULL);
	}
	else
	{
		gcLogger.Debug2(szMethod, " Allocate [NULL]", NULL);
	}
#endif // _DEBUG
#endif // DEBUG_OBJECT_ALLOCATION
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LogObjectAllocationFailure(const char* szClass, OIndex oi, const char* szName, const char* szMethod)
{
#ifdef _DEBUG
	char* szIndex;

	szIndex = IndexToString(oi);
	gcLogger.Debug2(szMethod, " Allocate FAILED! [", szClass, ": ", szIndex, " ", szName, "]", NULL);
#endif // _DEBUG
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void LogObjectDestruction(CBaseObject* pcObject, const char* szMethod)
{
#ifdef DEBUG_OBJECT_ALLOCATION
#ifdef _DEBUG
	char*	szClass;
	char*	szName;
	char*	szIndex;
	char*	szAddress;

	if (pcObject != NULL)
	{
		szClass = pcObject->ClassName();
		szIndex = IndexToString(pcObject->GetIndex());
		szName = pcObject->GetName();
		szAddress = PointerToString(pcObject);
		gcLogger.Debug2(szMethod, " Kill [", szClass, ": ", szIndex, " ", szName, " (", szAddress, ")]", NULL);
	}
	else
	{
		gcLogger.Debug2(szMethod, " Kill [NULL]", NULL);
	}
#endif // _DEBUG
#endif // DEBUG_OBJECT_ALLOCATION
}


//////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////
void ObjectCallbackNotSet(CBaseObject* pcObject)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////
CObjects::CObjects()
{
	mbInitialised = false;
	mpcUnknownsAllocatingFrom = NULL;
	mpcDataConnection = NULL;
	mpcSequenceConnection = NULL;
	muiWalkStamp = 0;
	muiForwardersMarked = 0;
	mbWorker = false;
	mbCountUnrooted = false;
	mbCountUnrootedPaused = false;
	muiUnrootedRemovals = 0;
	muiUnrootedWalked = 0;
	mcIndexLock.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::FreeLayerSchemas(void)
{
	size			i;
	CObjectSchema*	pcLayerSchema;

	for (i = 0; i < mapcLayerSchemas.NumElements(); i++)
	{
		pcLayerSchema = mapcLayerSchemas.GetPtr(i);
		SafeKill(pcLayerSchema);
	}
	mapcLayerSchemas.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: the constructor sets them, and they outlive a Kill; mcUnrootedClasses is made by SetCountUnrooted.
void CObjects::Init(CUnknowns* pcUnknownsAllocatingFrom, CStackPointers* pcStackPointers, CDataConnection* pcDataConnection, CSequenceConnection* pcSequenceConnection)
{
	mpcUnknownsAllocatingFrom = pcUnknownsAllocatingFrom;
	mpcStackPointers = pcStackPointers;

	mpcDataConnection = pcDataConnection;
	mpcSequenceConnection = pcSequenceConnection;
	ReadSchema();

	mAllocationCallback = &ObjectCallbackNotSet;
	mHollowAllocationCallback = &ObjectCallbackNotSet;
	mDestructionCallback = &ObjectCallbackNotSet;

	mcMemory.Init();
	mcSource.Init(this);
	mcClasses.Init(this);

	mbInitialised = true;
	mbValidateConsistency = true;
	mcRemovalContext.Init();
	mcWeakFroms.Init();
	maapcWaitingToBeFreed.Init();
	maoiHeldByRecord.Init();
	SetCheckpointLimits(CHECKPOINT_MILLISECONDS, CHECKPOINT_BYTES);
	miLastCommit = GetDebugTickCount();
	masForwarders.Init();
	muiForwardersMarked = 0;
	muiLoading = 0;
	mbWorker = false;
	mcDistCalculators.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The store's schema, read as this is made, before any class is
// registered, so each class is given the store's number.  A store with
// none is new, or refused if it holds objects.  In a stack of layers it is the highest layer's that holds
// one, and each layer below has its own read too, the numbers its
// records were written with.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::ReadSchema(void)
{
	size					uiLayers;
	size					i;
	CDataReader*			pcLayer;
	CObjectSchema*			pcLayerSchema;
	SIndexTreeFileIterator	sIter;

	mcSchema.Init();
	mapcLayerSchemas.Init();
	mbSchemaChanged = false;
	mbSchemaStored = false;
	mbSchemaUnreadable = false;
	mbSchemaMissing = false;
	mbSchemaInWritable = false;
	meSchemaCheck = (mpcDataConnection == NULL) ? SC_Passed : SC_Unchecked;
	mszSchemaName.Init();
	mpcEvolver = NULL;
	muiMajorVersion = 0;
	muiMinorVersion = 0;
	if (mpcDataConnection == NULL)
	{
		return;
	}

	mbSchemaInWritable = (mpcDataConnection->LayerOf(SCHEMA_O_INDEX) == 0);
	if (mpcDataConnection->Contains(SCHEMA_O_INDEX))
	{
		mbSchemaStored = true;
		if (!ReadStoreSchema(mpcDataConnection, &mcSchema))
		{
			mbSchemaUnreadable = true;
			gcLogger.Error2(__METHOD__, " The store's schema, its record at index [", IndexToString(SCHEMA_O_INDEX), "], can't be read.", NULL);
		}
	}
	else
	{
		mbSchemaMissing = (mpcDataConnection->StartIndexIteration(&sIter, NULL, NULL, 0) != INVALID_O_INDEX) || mpcDataConnection->HasIterationFailed();
	}

	uiLayers = mpcDataConnection->NumLayers();
	for (i = 1; i < uiLayers; i++)
	{
		pcLayer = mpcDataConnection->GetLayer(i);
		pcLayerSchema = NULL;
		if (pcLayer->Contains(SCHEMA_O_INDEX))
		{
			pcLayerSchema = NewMalloc<CObjectSchema>();
			pcLayerSchema->Init();
			if (!ReadStoreSchema(pcLayer, pcLayerSchema))
			{
				mbSchemaUnreadable = true;
				gcLogger.Error2(__METHOD__, " The schema of the store's layer [", SizeToString(i), "] can't be read.", NULL);
			}
		}
		mapcLayerSchemas.Add(pcLayerSchema);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The schema record of the store pcReader reads into pcSchema; false if
// it can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ReadStoreSchema(CDataReader* pcReader, CObjectSchema* pcSchema)
{
	lsize			uiDataSize;
	CRecordMemory	cRecord;
	void*			pvRecord;
	CMemoryFile		cMemory;
	CObjectReader	cReader;
	bool			bResult;

	pvRecord = CInternalObjectDeserialiser::GetRecord(pcReader, SCHEMA_O_INDEX, &cRecord, &uiDataSize);
	if (pvRecord == NULL)
	{
		return false;
	}
	cMemory.Init(pvRecord, uiDataSize);
	cMemory.Open(EFM_Read);
	cReader.Init(&cMemory, NULL);
	cReader.SetSchema(pcSchema);
	bResult = cReader.ReadSchema(pcSchema);
	cMemory.Close();
	cReader.Kill();
	cMemory.Kill();
	cRecord.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema whose numbers the record of oi was written with: that of
// the layer it is read from, if it is a layer below the top with a schema
// of its own, else the store's.
//
//////////////////////////////////////////////////////////////////////////
CObjectSchema* CObjects::GetSchemaOfRecord(OIndex oi)
{
	size			uiLayer;
	CObjectSchema*	pcLayerSchema;

	if (mapcLayerSchemas.NumElements() == 0)
	{
		return &mcSchema;
	}
	uiLayer = mpcDataConnection->LayerOf(oi);
	if ((uiLayer == 0) || (uiLayer > mapcLayerSchemas.NumElements()))
	{
		return &mcSchema;
	}
	pcLayerSchema = mapcLayerSchemas.GetPtr(uiLayer - 1);
	return (pcLayerSchema != NULL) ? pcLayerSchema : &mcSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema put to the data connection as a record of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::WriteSchema(void)
{
	CMemoryFile		cMemory;
	CObjectWriter	cWriter;
	bool			bResult;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	cWriter.SetSchema(&mcSchema);
	bResult = cWriter.WriteSchema(&mcSchema);
	bResult = bResult && mpcDataConnection->Put(SCHEMA_O_INDEX, SCHEMA_OBJECT_NAME, cMemory.GetBufferPointer(), cMemory.GetBufferSize());
	cMemory.Close();
	cWriter.Kill();
	cMemory.Kill();
	if (!bResult)
	{
		return gcLogger.Error2(__METHOD__, " Could not write the store's schema.", NULL);
	}
	mbSchemaChanged = false;
	mbSchemaInWritable = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjectSchema* CObjects::GetSchema(void)
{
	return &mcSchema;
}


//////////////////////////////////////////////////////////////////////////
//
// The number a program's class szClassName has: the store's, or, for a
// class new to it, the next, which the class takes into the schema when
// its first object is stored.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjects::GetClassTypeFor(const char* szClassName)
{
	uint32	uiClassType;

	uiClassType = mcSchema.GetClassType(szClassName);
	if (uiClassType == SCHEMA_NO_CLASS_TYPE)
	{
		uiClassType = mcSchema.TakeNextClassType();
	}
	return uiClassType;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema the program's stores are of, its classes' major version and
// its own minor version.  Called before the store is first used: the
// defaults are no name and version 0.0.  Without a store it may be called
// at any time, for the files the program writes and reads.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetSchemaIdentity(const char* szSchemaName, uint32 uiMajorVersion, uint32 uiMinorVersion)
{
	if ((mpcDataConnection != NULL) && (meSchemaCheck != SC_Unchecked))
	{
		gcLogger.Error2(__METHOD__, " The schema's name and versions are set after the store was first used.", NULL);
	}
	mszSchemaName.Set(szSchemaName);
	muiMajorVersion = uiMajorVersion;
	muiMinorVersion = uiMinorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ESchemaCheck CObjects::GetSchemaCheck(void)
{
	return meSchemaCheck;
}


//////////////////////////////////////////////////////////////////////////
//
// The schema of each layer below the top that holds one, checked as the
// store's is, unless something has failed already: every layer must be
// of the program's schema and classes.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::CheckLayerSchemas(CChars* pszFailure)
{
	size			i;
	CObjectSchema*	pcLayerSchema;
	CChars			szLayerFailure;

	for (i = 0; (i < mapcLayerSchemas.NumElements()) && pszFailure->Empty(); i++)
	{
		pcLayerSchema = mapcLayerSchemas.GetPtr(i);
		if (pcLayerSchema != NULL)
		{
			szLayerFailure.Init();
			CheckSchemaAgainstProgram(pcLayerSchema, &szLayerFailure);
			if (!szLayerFailure.Empty())
			{
				pszFailure->Append("of its layer [");
				pszFailure->Append(i + 1);
				pszFailure->Append("], ");
				pszFailure->Append(szLayerFailure);
			}
			szLayerFailure.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The check at open, made before the store's first read or write, once
// every class it holds can have been registered: a schema that can't be
// read or a store of objects with none, then as CheckSchemaAgainstProgram
// says, then each layer below a stack's top.  What fails is named, logged
// once, and the store refused from then.  A new store takes the program's
// name and versions; one this program will write to, its minor version.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::CheckSchema(void)
{
	CChars	szFailure;

	if (meSchemaCheck != SC_Unchecked)
	{
		return meSchemaCheck == SC_Passed;
	}
	if (!mbSchemaStored && !mbSchemaMissing)
	{
		mcSchema.SetIdentity(mszSchemaName.Text(), muiMajorVersion, muiMinorVersion);
		meSchemaCheck = SC_Passed;
		return true;
	}

	szFailure.Init();
	if (mbSchemaUnreadable)
	{
		szFailure.Append("its schema can't be read");
	}
	else if (mbSchemaMissing)
	{
		szFailure.Append("it holds objects but no schema: it was written before stores held one");
	}
	else
	{
		CheckSchemaAgainstProgram(&mcSchema, &szFailure);
		CheckLayerSchemas(&szFailure);
	}

	if (!szFailure.Empty())
	{
		gcLogger.Error2(__METHOD__, " The store can't be used: ", szFailure.Text(), ".", NULL);
		szFailure.Kill();
		meSchemaCheck = SC_Refused;
		return false;
	}
	szFailure.Kill();

	if (mcSchema.GetMinorVersion() != muiMinorVersion)
	{
		mcSchema.SetMinorVersion(muiMinorVersion);
		mbSchemaChanged = true;
	}
	meSchemaCheck = SC_Passed;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What, of a store's or a file's schema, refuses it in this program, said
// in *pszFailure: an evolution started and not finished, another schema
// name, other sizes on disk, another major version, then a class the
// program hasn't or that isn't as it was written; nothing if it passes.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::CheckSchemaAgainstProgram(CObjectSchema* pcSchema, CChars* pszFailure)
{
	if (pcSchema->IsEvolving())
	{
		pszFailure->Append("an evolution of it from major version [");
		pszFailure->Append(pcSchema->GetEvolvingFrom());
		pszFailure->Append("] to [");
		pszFailure->Append(pcSchema->GetEvolvingTo());
		pszFailure->Append("] was started and didn't finish");
	}
	else if (!mszSchemaName.Equals(pcSchema->GetName()))
	{
		pszFailure->Append("it is of schema [");
		pszFailure->Append(pcSchema->GetName());
		pszFailure->Append("], and this program's is [");
		pszFailure->Append(mszSchemaName);
		pszFailure->Append("]");
	}
	else if (!pcSchema->HasSizesOnDisk())
	{
		pszFailure->Append("it was written with sizes ");
		pcSchema->AppendSizes(pszFailure);
		pszFailure->Append(", before every build wrote ");
		CObjectSchema::AppendSizesOnDisk(pszFailure);
	}
	else if (pcSchema->GetMajorVersion() != muiMajorVersion)
	{
		pszFailure->Append("its classes are at major version [");
		pszFailure->Append(pcSchema->GetMajorVersion());
		pszFailure->Append("], and this program's are at [");
		pszFailure->Append(muiMajorVersion);
		pszFailure->Append("]: it is evolved first");
	}
	else
	{
		CheckSchemaClasses(pcSchema, pszFailure);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's schema lets it be read in this program, which is
// logged if not.  Its classes are marked as they are checked, for the
// reader of its objects (CObjectReader::SetFileSchema).
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::CheckFileSchema(CObjectSchema* pcSchema)
{
	OBJECTS_WRITE();

	CChars	szFailure;
	bool	bPasses;

	szFailure.Init();
	CheckSchemaAgainstProgram(pcSchema, &szFailure);
	bPasses = szFailure.Empty();
	if (!bPasses)
	{
		gcLogger.Error2(__METHOD__, " The file can't be read: ", szFailure.Text(), ".", NULL);
	}
	szFailure.Kill();
	return bPasses;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives a file's schema the program's name and versions, as its store's
// schema has them: the schema the file is written with.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::IdentifyFileSchema(CObjectSchema* pcSchema)
{
	pcSchema->SetIdentity(mszSchemaName.Text(), muiMajorVersion, muiMinorVersion);
}


//////////////////////////////////////////////////////////////////////////
//
// Each class a store or file holds against the program's, described from its
// Class() as an object of it made now is.  An object is made of each
// class the program can construct; a class only ever embedded is checked
// as an object embedded in one of those is.  The first class the program
// hasn't, or that isn't as stored, is said in *pszFailure.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::CheckSchemaClasses(CObjectSchema* pcSchema, CChars* pszFailure)
{
	size						i;
	CObjectClassDescription*	pcStored;
	CBaseObject*				pcObject;
	bool						bMatches;

	for (i = 0; i < pcSchema->NumClasses(); i++)
	{
		pcStored = pcSchema->GetClass(i);
		if ((pcStored->meMatch == OCM_Unchecked) && GetConstructors()->Contains(pcStored->mszName.Text()))
		{
			pcObject = AllocateUninitialisedByClassName(pcStored->mszName.Text(), "", INVALID_O_INDEX);
			if (pcObject == NULL)
			{
				pszFailure->Append("an object of class [");
				pszFailure->Append(pcStored->mszName);
				pszFailure->Append("] can't be made");
				return false;
			}
			bMatches = CheckSchemaObject(pcSchema, pcObject, pszFailure);
			pcObject->Deallocate();
			mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
			ReturnOnFalse(bMatches);
		}
	}

	for (i = 0; i < pcSchema->NumClasses(); i++)
	{
		pcStored = pcSchema->GetClass(i);
		if (pcStored->meMatch == OCM_Unchecked)
		{
			pszFailure->Append("it holds class [");
			pszFailure->Append(pcStored->mszName);
			pszFailure->Append("], which this program hasn't");
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject's class against the store's description of it, if it has one,
// then the classes of the objects embedded in it.  A class the schema
// doesn't hold is passed: a class holding one isn't as written.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::CheckSchemaObject(CObjectSchema* pcSchema, CBaseObject* pcObject, CChars* pszFailure)
{
	CObjectClassDescription*	pcStored;
	CObjectClassDescription		cNow;
	CChars						szDifference;
	bool						bDiffers;
	size						i;

	pcStored = pcSchema->GetClass(pcObject->ClassName());
	if ((pcStored != NULL) && (pcStored->meMatch == OCM_Unchecked))
	{
		cNow.Init(pcObject);
		szDifference.Init();
		bDiffers = pcStored->Differs(&cNow, &szDifference);
		cNow.Kill();
		if (bDiffers)
		{
			pcStored->meMatch = OCM_Differs;
			pszFailure->Append("class [");
			pszFailure->Append(pcStored->mszName);
			pszFailure->Append("] isn't as it was written, ");
			pszFailure->Append(szDifference);
			pszFailure->Append(", and the major version [");
			pszFailure->Append(muiMajorVersion);
			pszFailure->Append("] wasn't raised");
			szDifference.Kill();
			return false;
		}
		szDifference.Kill();
		pcStored->meMatch = OCM_Matches;
	}

	for (i = 0; i < pcObject->NumEmbeddedFields(); i++)
	{
		ReturnOnFalse(CheckSchemaObject(pcSchema, pcObject->GetEmbeddedField(i), pszFailure));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A worker thread's own object system: no database, its indexes from the
// main object system's sequence, and the worker its home.  Its unknowns
// allocate from what the main one's do (CUnknowns::InitSharing), and it
// validates as main does.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::InitWorker(CObjects* pcMain, CUnknowns* pcUnknowns, CStackPointers* pcStackPointers, CSequenceConnection* pcSequenceConnection)
{
	Init(pcUnknowns, pcStackPointers, NULL, pcSequenceConnection);
	mbValidateConsistency = pcMain->IsValidationEnabled();
	mbWorker = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::Kill(void)
{
	OBJECTS_WRITE();

	size	i;

	mbInitialised = false;

	//The objects' memory is given back one by one: what allocates them (the global unknowns, from gcSystemAllocator)
	//outlives this, and doesn't give its memory back as a whole.  No other thread uses objects now.
	Collect();
	FreeForwardersInside(true);
	ValidateNoDirty();
	FreeAllInKillOrder(true);

	masForwarders.Kill();
	for (i = 0; i < maapcWaitingToBeFreed.NumElements(); i++)
	{
		maapcWaitingToBeFreed.Get(i)->Kill();
	}
	maapcWaitingToBeFreed.Kill();
	maoiHeldByRecord.Kill();
	mcRemovalContext.Kill();
	mcWeakFroms.Kill();

	mpcDataConnection = NULL;
	mpcSequenceConnection = NULL;

	mcClasses.Kill();
	mszSchemaName.Kill();
	FreeLayerSchemas();
	mcSchema.Kill();
	mcSource.Kill();
	mcMemory.Kill();
	mcDistCalculators.Kill();

	mpcUnknownsAllocatingFrom = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A from of pcTo (a heap from if bHeapFrom, otherwise a stack from) has
// been unlinked.  Frees what can no longer be reached: the one place that
// decides.
//
//////////////////////////////////////////////////////////////////////////
EFreeResult CObjects::FromRemoved(CEmbeddedObject* pcTo, bool bHeapFrom)
{
	OBJECTS_INSIDE();

	CBaseObject*			pcObject;
	CDistCalculator*		pcDistCalculator;
	CArrayBaseObjectPtr*	papcKilled;
	EFreeResult				eResult;
	bool					bUnrooted;

	pcObject = pcTo->GetEmbeddingContainer();
	if (pcObject->IsRoot())
	{
		return FR_NotFreed;
	}

	//Already in the batch being freed (a pointer changed in a Free()).  Working out what this detaches would find the
	//whole batch again, for every such change.
	if (pcObject->GetFlags() & OBJECT_FLAGS_FREED)
	{
		return FR_NotFreed;
	}

	//Only a stack from went and it is still attached to the root.
	if ((pcObject->GetDistToRoot() > ROOT_DIST_TO_ROOT) && !bHeapFrom)
	{
		return FR_NotFreed;
	}

	bUnrooted = mbCountUnrooted && !mbCountUnrootedPaused && bHeapFrom && (pcObject->GetDistToRoot() < ROOT_DIST_TO_ROOT) && !mcRemovalContext.IsBusy();
	pcDistCalculator = StartDistCalculator();
	papcKilled = pcDistCalculator->Calculate(pcObject, bHeapFrom);
	if (bUnrooted)
	{
		CountUnrooted(pcObject, pcDistCalculator->NumTouched());
	}

	//Only objects allocated in Objects are ever detached: an object on the stack is killed when it goes out of scope.
	if (papcKilled->NumElements() == 0)
	{
		eResult = FR_NotFreed;
	}
	else
	{
		eResult = FR_Freed;
		RemoveInKillOrder(papcKilled);
	}

	StopDistCalculator();
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A calculator for working out what a removal detaches, started (its
// arrays empty, their memory kept from the last calculation at its depth:
// FromRemoved's scratch arrays).
// The Frees its removal runs can start another, deeper one.  Each is
// stopped once what it found has been removed.
//
//////////////////////////////////////////////////////////////////////////
CDistCalculator* CObjects::StartDistCalculator(void)
{
	return mcDistCalculators.Start(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::StopDistCalculator(void)
{
	mcDistCalculators.Stop();
}


//////////////////////////////////////////////////////////////////////////
//
// How many calculators are kept: the deepest removals have nested.
//
//////////////////////////////////////////////////////////////////////////
size CObjects::NumDistCalculators(void) const
{
	return mcDistCalculators.NumCalculators();
}


//////////////////////////////////////////////////////////////////////////
//
// Counting the heap pointers removed inside objects not attached to the
// root: objects are
// meant to be attached, so one held only from the stack while it changes
// is an anomaly; tests turn this on and expect none.  Turning it on
// starts the counts again; they last through Init and Kill, so a suite
// can count all its tests, and are kept when it is turned off (which
// frees the classes: turn it off before the program ends).  The objects
// walked are those the removal's walk touched: none when the object is
// still held (CDistCalculator::IsStillHeld).  Not counted while a batch
// is being freed: its Free()s let go of what died with them, and objects
// freed later in the batch (Nes ones) aren't marked freed yet.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetCountUnrooted(bool bCount)
{
	if (mbCountUnrooted)
	{
		mcUnrootedClasses.Kill();
	}
	mbCountUnrooted = bCount;
	if (bCount)
	{
		muiUnrootedRemovals = 0;
		muiUnrootedWalked = 0;
		mcUnrootedClasses.Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A test of objects held only from the stack on purpose (how StandardLib
// keeps them) pauses the count while it runs; the counts are kept.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::PauseCountUnrooted(bool bPaused)
{
	mbCountUnrootedPaused = bPaused;
}


size CObjects::NumUnrootedRemovals(void) { return muiUnrootedRemovals; }
size CObjects::NumUnrootedWalked(void) { return muiUnrootedWalked; }
CMapStringInt* CObjects::GetUnrootedClasses(void) { return &mcUnrootedClasses; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::CountUnrooted(CBaseObject* pcObject, size uiWalked)
{
	const char*		szClass;

	muiUnrootedRemovals++;
	muiUnrootedWalked += uiWalked;
	szClass = pcObject->ClassName();
	mcUnrootedClasses.Put(szClass, mcUnrootedClasses.Get(szClass, 0) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Objects with Nes pointers to them are removed after the objects that
// depend on them, in a batch of their own, each after the others in it
// that hold Nes pointers to it.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::RemoveInKillOrder(CArrayBaseObjectPtr* papcKilled)
{
	OBJECTS_INSIDE();

	CKillOrderCalculator	cKillOrder;
	CArrayBaseObjectPtr*	papcKilledNesObjects;

	//Calculate removes Nes objects from papcKilled and puts them into papcKilledNesObjects.
	cKillOrder.Init(papcKilled);
	papcKilledNesObjects = cKillOrder.Calculate();
	Remove(papcKilled, papcKilledNesObjects);
	cKillOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A new walk: the objects it visits are stamped with what this returns
// (and the steps after it, see WALK_STAMP_STEP), so it can tell them from
// those it hasn't.  A walk started while another is still under way
// restamps what it visits, and the first then takes those for unvisited:
// a walk that calls code that walks (a validator, CanFindRoot) must not
// rely on its stamps afterwards.  Validation uses flags (DUMPED,
// TESTED_FOR_SANITY) for that reason.  Nothing ends a walk, so this can't
// be checked.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjects::StartWalk(void)
{
	OBJECTS_INSIDE();

	muiWalkStamp += WALK_STAMP_STEP;
	if (muiWalkStamp == 0)
	{
		ClearWalkStamps();
	}
	return muiWalkStamp;
}


//////////////////////////////////////////////////////////////////////////
//
// The stamps have come round to 0: every object's is cleared, so that
// none looks visited to the walks to come.  Apart from StartWalk, which
// every walk calls: this is seldom.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void CObjects::ClearWalkStamps(void)
{
	SIndexesIterator	sIter;
	CBaseObject*		pcBaseObject;

	if (mbInitialised)
	{
		pcBaseObject = mcMemory.StartIteration(&sIter);
		while (pcBaseObject)
		{
			pcBaseObject->SetWalkStamp(0);
			pcBaseObject = mcMemory.Iterate(&sIter);
		}
	}
	muiWalkStamp = WALK_STAMP_STEP;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::TestSetWalkStamp(uint32 uiWalkStamp)
{
	muiWalkStamp = uiWalkStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetAllocationCallback(ObjectCallback fCallback)
{
	mAllocationCallback = fCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetHollowAllocationCallback(ObjectCallback fCallback)
{
	mHollowAllocationCallback = fCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetDestructionCallback(ObjectCallback fCallback)
{
	mDestructionCallback = fCallback;
}


//////////////////////////////////////////////////////////////////////////
//
// Saves every dirty object.  Its dirty objects
// are gathered with the object system's lock held once; then each, held
// by a Ptr, is saved on its own (CBaseObject::Flush), taking its fields
// lock, if it has one, before the object system's lock: so a thread
// holding an object's fields lock may come into the object system while
// a flush runs.  What was assigned before the flush began is saved; an
// object made dirty after its gathering is saved by the next flush.
// With no database the dirty objects are marked clean.
//
// An object that was never stored, that has no path to the root and that
// no record points at is left out.  It isn't part of the stored world, and
// leaving it out isn't a failure.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Flush(void)
{
	CArrayOIndex	aoiDirty;
	lsize			i;
	bool			bResult;

	aoiDirty.Init();
	if (!GatherDirty(&aoiDirty))
	{
		aoiDirty.Kill();
		return true;
	}

	//The objects saved can point at new ones nothing else would have saved, which are saved then, and so on.
	bResult = true;
	while (aoiDirty.NumElements() > 0)
	{
		for (i = 0; i < aoiDirty.NumElements(); i++)
		{
			CPointer	pObject;

			//An object freed since it was gathered was saved as it was freed.
			pObject = GetDirtyFromMemory(aoiDirty.GetValue(i));
			if (pObject.IsNotNull())
			{
				bResult &= pObject.BaseObject()->Flush();
			}
		}
		TakeHeldByRecord(&aoiDirty);
	}
	aoiDirty.Kill();

	bResult &= FlushDataConnection(bResult);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dirty objects flushed, then what the database has been given so
// far committed, as far as it commits (CDataConnection::CommitSoFar): a
// Codabase's direct session commits durably and goes on.  With no
// database, only the flush.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: CUnknowns::SaveKnownType shares only the shape of a guard and a call.
bool CObjects::CommitSoFar(void)
{
	ReturnOnFalse(Flush());
	if (mpcDataConnection == NULL)
	{
		return true;
	}
	return CommitDataConnection();
}


//////////////////////////////////////////////////////////////////////////
//
// Saves the whole world in one commit if it is time to, and returns at once
// if it isn't: a set time after the last commit, or once a set number of
// bytes wait in the data connection (SetCheckpointLimits).  A crash takes the
// world back to the last checkpoint, never to part of a change.
//
// The changed objects are saved before it returns, but a Codabase writes its
// files on a thread of its own while the program goes on.  A checkpoint that
// comes due before that is done waits for a later call, unless the bytes
// waiting have reached the limit again: then this waits for the disk.
//
// Called between two ticks, when every change that belongs with another has
// been made: no other thread may be part way through one.  The caller sees
// to that, as the object system's lock covers one call only.
//
// False if the world couldn't be saved, or if the last checkpoint turns out
// not to have been.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Checkpoint(void)
{
	if (!IsCheckpointDue())
	{
		return true;
	}
	if (HasCheckpointFailed())
	{
		return gcLogger.Error2(__METHOD__, " The last checkpoint could not be written.  Nothing more can be saved until the store is opened again.", NULL);
	}
	ReturnOnFalse(Flush());
	return StartCommitDataConnection();
}


//////////////////////////////////////////////////////////////////////////
//
// iMilliseconds after a commit the next is due, or once uiBytes of saved
// objects wait for one: those saved as they were freed, killed, evicted or
// destroyed.  Changed objects still in memory aren't counted.  0 for either
// makes every checkpoint due.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SetCheckpointLimits(int64 iMilliseconds, lsize uiBytes)
{
	OBJECTS_WRITE();

	miCheckpointMilliseconds = iMilliseconds;
	muiCheckpointBytes = uiBytes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::IsCheckpointDue(void)
{
	OBJECTS_WRITE();

	ECommitProgress	eProgress;

	if (mpcDataConnection == NULL)
	{
		return false;
	}
	eProgress = mpcDataConnection->CommitProgress();
	if (eProgress == CP_Failed)
	{
		//To be told of at once, not when the next one would have been.
		return true;
	}
	if ((eProgress == CP_None) && ((GetDebugTickCount() - miLastCommit) >= miCheckpointMilliseconds))
	{
		return true;
	}
	return mpcDataConnection->UncommittedBytes() >= muiCheckpointBytes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::HasCheckpointFailed(void)
{
	OBJECTS_WRITE();

	return mpcDataConnection->CommitProgress() == CP_Failed;
}


//////////////////////////////////////////////////////////////////////////
//
// The dirty objects in memory that need saving, for Flush.  One with
// nowhere to be saved (not stored, not pointed at by a record and not
// reachable from the root) is left as it is, neither held nor saved, so
// that the flush frees nothing.  False if there is no database: then
// the dirty objects are marked clean, as nowhere will have them.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::GatherDirty(CArrayOIndex* paoiDirty)
{
	OBJECTS_WRITE();

	SIndexesIterator	sIter;
	OIndex				oi;
	CBaseObject*		pcBaseObject;
	bool				bCanFindRoot;
	bool				bDirty;

	if (mpcDataConnection)
	{
		//Those marked already are found here.  Any marked from now on are taken by Flush (TakeHeldByRecord).
		maoiHeldByRecord.ReInit();
		oi = StartMemoryIteration(&sIter);
		while (oi != INVALID_O_INDEX)
		{
			pcBaseObject = GetFromMemory(oi);
			if (pcBaseObject->NeedsSaving())
			{
				paoiDirty->Add(oi);
			}
			oi = IterateMemory(&sIter);
		}
		return true;
	}
	else
	{
		//No backing data connection so just discard everything.  I.e. mark it as saved.
		oi = StartMemoryIteration(&sIter);
		while (oi != INVALID_O_INDEX)
		{
			pcBaseObject = GetFromMemory(oi);
			bCanFindRoot = pcBaseObject->GetDistToRoot() != UNATTACHED_DIST_TO_ROOT;
			bDirty = pcBaseObject->IsDirty();

			if (bDirty && bCanFindRoot)
			{
				pcBaseObject->SetDirty(false);
			}
			oi = IterateMemory(&sIter);
		}
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The object with index oi, held, if it is in memory and dirty; else NULL.
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::GetDirtyFromMemory(OIndex oi)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	CPointer		pObject;

	pcObject = GetFromMemory(oi);
	if ((pcObject != NULL) && !pcObject->IsHollow() && pcObject->NeedsSaving())
	{
		pObject.AssignObjectInside(pcObject);
	}
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects marked held by a record since the last call, for a flush to
// save: paoiHeld is emptied first.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::TakeHeldByRecord(CArrayOIndex* paoiHeld)
{
	OBJECTS_WRITE();

	paoiHeld->ReInit();
	paoiHeld->InsertArrayAfterEnd(&maoiHeldByRecord);
	maoiHeldByRecord.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// bWhole: everything that needed saving was saved, so the database has the
// whole world and may commit it.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::FlushDataConnection(bool bWhole)
{
	OBJECTS_WRITE();

	bool	bResult;

	bResult = mpcDataConnection->Flush(false);
	if (bWhole && bResult)
	{
		mpcDataConnection->SetWorldState(WS_Whole);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::CommitDataConnection(void)
{
	OBJECTS_WRITE();

	bool	bResult;

	//The time to the next checkpoint starts once this is done, so a slow disk leaves the program its time between them.
	bResult = mpcDataConnection->CommitSoFar();
	miLastCommit = GetDebugTickCount();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As CommitDataConnection, but the connection may write it on a thread of its
// own.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::StartCommitDataConnection(void)
{
	OBJECTS_WRITE();

	bool	bResult;

	bResult = mpcDataConnection->StartCommit();
	miLastCommit = GetDebugTickCount();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateNoDirty(void)
{
	OBJECTS_READ();

	//ObjectsFlush or ObjectsDiscard must be called before Objects is killed.
	return mcMemory.ValidateNoDirty();
}


//////////////////////////////////////////////////////////////////////////
//
// Throws away every change in memory: each object is marked clean, so
// nothing is saved and Kill finds nothing dirty.  What was saved since the
// last flush, as objects were freed, is part of those changes: the
// database drops it rather than commit half of them.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::Discard(void)
{
	OBJECTS_WRITE();

	SIndexesIterator	sIter;
	OIndex				oi;
	CBaseObject*		pcObject;

	oi = StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		pcObject = GetFromMemory(oi);
		pcObject->SetDirty(false);
		pcObject->SetHeldByRecord(false);
		oi = IterateMemory(&sIter);
	}
	maoiHeldByRecord.ReInit();
	if (mpcDataConnection != NULL)
	{
		mpcDataConnection->SetWorldState(WS_Discarded);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Collects the holders a serialised object was saved with (their
// OIndexes) instead of allocating anything.
//
//////////////////////////////////////////////////////////////////////////
class CStoredHeapFromsCollector : public CDependentReadObjects
{
public:
	CArrayOIndex*		mpaoiHolders;
	CDataConnection*	mpcDataConnection;

	//noinspection DataClump: a pointer as its record has it, which is taken apart as soon as it is read.
	bool AddDependent(CObjectIdentifier* pcHeader, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingPtrToBeUpdated, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex, bool* pbMissing) override
	{
		return true;
	}

	bool AddReverseDependent(CObjectIdentifier* pcHeader, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingHeapFrom, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex) override
	{
		OIndex	oi;

		oi = pcHeader->moi;
		if ((oi == INVALID_O_INDEX) && pcHeader->IsNamed())
		{
			oi = mpcDataConnection->GetIndex(pcHeader->mszObjectName.Text());
		}
		if ((oi != INVALID_O_INDEX) && (oi != NULL_O_INDEX))
		{
			mpaoiHolders->Add(oi);
		}
		return true;
	}

	CBaseObject* AllocateForDeserialisation(CObjectHeader* pcHeader) override
	{
		return NULL;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The holders pcObject's record in the database was saved with.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::GetStoredHeapFroms(CBaseObject* pcObject, CArrayOIndex* paoiHolders)
{
	OBJECTS_WRITE();

	CStoredHeapFromsCollector	cCollector;
	CObjectReader				cReader;
	CMemoryFile					cMemoryFile;
	CRecordMemory				cTemp;
	void*						pvSerialised;
	lsize						uiDataSize;
	bool						bResult;

	pvSerialised = CInternalObjectDeserialiser::GetRecord(mpcDataConnection, pcObject->GetIndex(), &cTemp, &uiDataSize);
	if (pvSerialised == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Object [", IndexToString(pcObject->GetIndex()), "] is not in the database.", NULL);
	}

	cCollector.mpaoiHolders = paoiHolders;
	cCollector.mpcDataConnection = mpcDataConnection;
	cMemoryFile.Init(pvSerialised, uiDataSize);
	cMemoryFile.Open(EFM_Read);
	cReader.Init(&cMemoryFile, &cCollector);
	bResult = cReader.ReadStoredHeapFroms(pcObject);
	cMemoryFile.Close();
	cReader.Kill();
	cMemoryFile.Kill();
	cTemp.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The object oi in memory, loaded if it is not or is a hollow.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::LoadForDestroy(OIndex oi)
{
	OBJECTS_INSIDE();

	CBaseObject*	pcObject;

	pcObject = GetFromMemory(oi);
	if ((pcObject != NULL) && !pcObject->IsHollow())
	{
		return true;
	}
	if (pcObject != NULL)
	{
		return pcObject->Dehollow() != NULL;
	}
	return Dehollow(oi) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes pcObject from the database as well as from memory (see
// Destroy(CArrayOIndex*)).  An object that was never stored is freed with
// the pointers to it cleared.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Destroy(CBaseObject* pcObject)
{
	OBJECTS_WRITE();

	CArrayOIndex	aoiDestroyed;
	bool			bResult;

	if (pcObject == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot destroy object [NULL].", NULL);
	}
	if (pcObject->IsEmbedded())
	{
		return gcLogger.Error2(__METHOD__, " Cannot destroy an embedded object.  Destroy the object it is embedded in.", NULL);
	}
	if (!pcObject->IsStored() || (mpcDataConnection == NULL))
	{
		if (pcObject->IsNamed(ROOT_NAME))
		{
			return gcLogger.Error2(__METHOD__, " Cannot destroy the root.", NULL);
		}
		//A record that points at it (it was to be saved for that) is loaded without the pointer.
		pcObject->SetHeldByRecord(false);
		pcObject->Kill();
		return true;
	}

	aoiDestroyed.Init();
	aoiDestroyed.Add(pcObject->GetIndex());
	bResult = Destroy(&aoiDestroyed);
	aoiDestroyed.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds oi to paoi if it is not there.
//
//////////////////////////////////////////////////////////////////////////
static void AddUniqueIndex(CArrayOIndex* paoi, OIndex oi)
{
	if (paoi->Find(oi) == ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		paoi->Add(oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the objects paoiDestroyed lists from the database as well as
// from memory.  Everything that points to them (their stored holders,
// read from their records) and everything they point to is loaded; the
// pointers from outside the set to them are cleared and those objects are
// left dirty, for the next flush to save without them (the database's
// records of them still point at the destroyed until it does); then the
// destroyed objects' records and names are removed.
// Pointers between the objects destroyed are not saved: they all go.  The
// objects they held that are not destroyed are left in the database for
// the database's garbage collection (objects that are not loaded may
// still hold them).
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Destroy(CArrayOIndex* paoiDestroyed)
{
	OBJECTS_WRITE();

	CArrayOIndex				aoiHolders;
	CArrayOIndex				aoiChanged;
	CArrayEmbeddedObjectPtr		apcTos;
	CEmbeddedObject*			pcEmbedded;
	CBaseObject*				pcObject;
	CBaseObject*				pcChanged;
	OIndex						oi;
	OIndex						oiOther;
	lsize						i;
	size						j;
	size						k;
	lsize						uiHolder;
	bool						bResult;
	bool						bValidateConsistency;

	if (mpcDataConnection == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot destroy objects without a database.", NULL);
	}

	//The objects destroyed, everything that points to them, as the database has it, and everything they point to, in memory.
	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		oi = paoiDestroyed->GetValue(i);
		if (!LoadForDestroy(oi))
		{
			return gcLogger.Error2(__METHOD__, " Could not load object [", IndexToString(oi), "] to destroy it.", NULL);
		}
		pcObject = GetFromMemory(oi);
		if (pcObject->IsNamed(ROOT_NAME))
		{
			return gcLogger.Error2(__METHOD__, " Cannot destroy the root.", NULL);
		}
		ReturnOnFalse(ValidateNoOtherThreadHolds(__METHOD__, pcObject));
	}
	bResult = true;
	for (i = 0; bResult && (i < paoiDestroyed->NumElements()); i++)
	{
		pcObject = GetFromMemory(paoiDestroyed->GetValue(i));
		if (pcObject->IsStored())
		{
			aoiHolders.Init();
			bResult = GetStoredHeapFroms(pcObject, &aoiHolders);
			for (uiHolder = 0; bResult && (uiHolder < aoiHolders.NumElements()); uiHolder++)
			{
				//The record can name a holder that has gone since without it being saved again: nothing to clear.
				oiOther = aoiHolders.GetValue(uiHolder);
				if ((GetFromMemory(oiOther) != NULL) || mpcDataConnection->Contains(oiOther))
				{
					bResult = LoadForDestroy(oiOther);
				}
			}
			aoiHolders.Kill();
		}

		apcTos.Init();
		pcObject->GetPointerTos(&apcTos);
		for (j = 0; bResult && (j < apcTos.NumElements()); j++)
		{
			bResult = LoadForDestroy(apcTos.GetPtr(j)->GetEmbeddingContainer()->GetIndex());
		}
		apcTos.Kill();
	}
	if (!bResult)
	{
		return gcLogger.Error2(__METHOD__, " Could not load the objects pointing to or from the objects destroyed.", NULL);
	}

	//The objects outside the set whose pointers to them, or holders, change.
	aoiChanged.Init();
	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		pcObject = GetFromMemory(paoiDestroyed->GetValue(i));
		for (j = 0; j < pcObject->NumEmbedded(); j++)
		{
			pcEmbedded = pcObject->GetEmbeddedObject(j);
			for (k = 0; k < pcEmbedded->NumHeapFroms(); k++)
			{
				oiOther = pcEmbedded->GetHeapFrom(k)->GetEmbeddingContainer()->GetIndex();
				if (paoiDestroyed->Find(oiOther) == ARRAY_LARGE_ELEMENT_NOT_FOUND)
				{
					AddUniqueIndex(&aoiChanged, oiOther);
				}
			}
		}
		apcTos.Init();
		pcObject->GetPointerTos(&apcTos);
		for (j = 0; j < apcTos.NumElements(); j++)
		{
			oiOther = apcTos.GetPtr(j)->GetEmbeddingContainer()->GetIndex();
			if (paoiDestroyed->Find(oiOther) == ARRAY_LARGE_ELEMENT_NOT_FOUND)
			{
				AddUniqueIndex(&aoiChanged, oiOther);
			}
		}
		apcTos.Kill();
	}
	for (i = 0; i < aoiChanged.NumElements(); i++)
	{
		pcChanged = GetFromMemory(aoiChanged.GetValue(i));
		if (pcChanged != NULL)
		{
			pcChanged->SetDirty(true);
		}
	}

	//The objects destroyed are not saved again.  Their own pointers are cleared first, so what they point to is saved
	//without them as holders.  Nothing is freed while they are cleared: the objects loaded here may have no path to the
	//root (they were loaded for this) and a free could take ones still being worked on.  So until FromRemoved has been
	//asked of each changed object the graph isn't consistent (an object that lost its only holder still has its old
	//distance to the root), and it isn't validated: Kill would otherwise do so after each destroyed object.
	bValidateConsistency = mbValidateConsistency;
	mbValidateConsistency = false;
	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		pcObject = GetFromMemory(paoiDestroyed->GetValue(i));
		pcObject->SetDirty(false);
		pcObject->SetStored(false);
		pcObject->SetHeldByRecord(false);
	}
	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		pcObject = GetFromMemory(paoiDestroyed->GetValue(i));
		pcObject->ClearPointerTos(false);
	}
	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		pcObject = GetFromMemory(paoiDestroyed->GetValue(i));
		if (pcObject != NULL)
		{
			pcObject->SetDirty(false);
			pcObject->Kill();
		}
	}

	//The objects changed are left dirty for the next flush: saving them here, with the
	//object system's lock held, would wait for their fields locks, which other threads may hold.  They are freed if
	//nothing reaches them any more (the objects only the destroyed ones held), and saved as they are freed.
	for (i = 0; i < aoiChanged.NumElements(); i++)
	{
		pcChanged = GetFromMemory(aoiChanged.GetValue(i));
		if (pcChanged != NULL)
		{
			FromRemoved(pcChanged, true);
		}
	}
	aoiChanged.Kill();

	mbValidateConsistency = bValidateConsistency;
#ifdef _DEBUG
	ValidateObjectsConsistency();
#endif // _DEBUG

	for (i = 0; i < paoiDestroyed->NumElements(); i++)
	{
		oi = paoiDestroyed->GetValue(i);
		if (mpcDataConnection->Contains(oi))
		{
			//The records of its holders still point at it until they are flushed.
			mpcDataConnection->SetWorldState(WS_Partial);
			bResult &= mpcDataConnection->Remove(oi);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Loads everything pcStart reaches through its pointers, following the
// pointers of what it loads in turn, and adds each object's OIndex
// (pcStart's first) to paoiLoaded.  The walk stops with an error if it
// would load more than uiMaxObjects objects: it could pull in the whole
// database.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::LoadForward(CBaseObject* pcStart, CArrayOIndex* paoiLoaded, size uiMaxObjects)
{
	OBJECTS_WRITE();

	CArrayEmbeddedObjectPtr		apcTos;
	CBaseObject*				pcObject;
	OIndex						oi;
	OIndex						oiTo;
	lsize						uiNext;
	size						j;

	if (pcStart == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot load forward from object [NULL].", NULL);
	}

	uiNext = paoiLoaded->NumElements();
	AddUniqueIndex(paoiLoaded, pcStart->GetEmbeddingContainer()->GetIndex());
	while (uiNext < paoiLoaded->NumElements())
	{
		oi = paoiLoaded->GetValue(uiNext);
		uiNext++;
		if (!LoadForDestroy(oi))
		{
			return gcLogger.Error2(__METHOD__, " Could not load object [", IndexToString(oi), "].", NULL);
		}
		pcObject = GetFromMemory(oi);

		apcTos.Init();
		pcObject->GetPointerTos(&apcTos);
		for (j = 0; j < apcTos.NumElements(); j++)
		{
			oiTo = apcTos.GetPtr(j)->GetEmbeddingContainer()->GetIndex();
			if (paoiLoaded->Find(oiTo) == ARRAY_LARGE_ELEMENT_NOT_FOUND)
			{
				if (paoiLoaded->NumElements() >= uiMaxObjects)
				{
					apcTos.Kill();
					return gcLogger.Error2(__METHOD__, " Loading forward from object [", IndexToString(pcStart->GetIndex()), "] reaches more than [", SizeToString(uiMaxObjects), "] objects.", NULL);
				}
				paoiLoaded->Add(oiTo);
			}
		}
		apcTos.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Empties memory, as a restart would without closing the database:
// everything that needs saving is saved, then every object is freed,
// transient ones too (unsaved).  What is used next is loaded again.
// It isn't eviction to make room: nothing in memory survives it.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::UnloadAll(void)
{
	OBJECTS_WRITE();

	bool	bResult;

	if (!ValidateNoOtherThreadHolds(__METHOD__))
	{
		return false;
	}

	Collect();
	bResult = SaveDirtyInMemory();
	if (bResult && (mpcDataConnection != NULL))
	{
		mpcDataConnection->SetWorldState(WS_Whole);
	}
	FreeAllInKillOrder(true);

	mcMemory.ReInit();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Flush before free, for everything in memory: every dirty object that can
// find the root or is stored is saved.  Unreachable objects that never
// reached the database are left to be freed without saving.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::SaveDirtyInMemory(void)
{
	SIndexesIterator	sIter;
	OIndex				oi;
	CBaseObject*		pcBaseObject;
	bool				bResult;
	lsize				i;

	if (!mpcDataConnection)
	{
		return true;
	}

	bResult = true;
	maoiHeldByRecord.ReInit();
	oi = StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		pcBaseObject = GetFromMemory(oi);
		if (pcBaseObject->NeedsSaving())
		{
			bResult &= pcBaseObject->Flush();
		}
		oi = IterateMemory(&sIter);
	}

	//The new objects those saved point at, and those they point at.
	for (i = 0; i < maoiHeldByRecord.NumElements(); i++)
	{
		pcBaseObject = GetFromMemory(maoiHeldByRecord.GetValue(i));
		if ((pcBaseObject != NULL) && pcBaseObject->NeedsSaving())
		{
			bResult &= pcBaseObject->Flush();
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::FreeAllInKillOrder(bool bDeallocate)
{
	//Frees every Object in memory the way a garbage collected batch is freed: Objects with Nes pointers to them are freed
	//after the Objects that depend on them and nothing is deallocated until every Object has been freed.
	//If bDeallocate is false the Objects are left allocated for Kill (they are released with the Unknowns).

	SIndexesIterator		sIter;
	OIndex					oi;
	CArrayBaseObjectPtr		apcAll;
	CArrayBaseObjectPtr		apcDependents;
	CArrayBaseObjectPtr*	papcNes;
	CArrayBaseObjectPtr*	papcRemaining;
	CKillOrderCalculator	cKillOrder;

	if (mcRemovalContext.IsBusy())
	{
		gcLogger.Error2(__METHOD__, " Cannot free all Objects whilst performing a removal.", NULL);
		return;
	}

	apcAll.Init();
	oi = StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		apcAll.Add(GetFromMemory(oi));
		oi = IterateMemory(&sIter);
	}

	if (apcAll.IsEmpty())
	{
		apcAll.Kill();
		return;
	}

	//Removals started while the Objects are freed (e.g. a Free that clears a pointer) are pushed onto the context instead of
	//being performed.  Objects in apcAll are skipped when the context is drained so none are freed twice.
	mcRemovalContext.Start(&apcAll);

	//The kill order must be calculated before anything is freed; freeing clears the Nes pointers it looks for.
	apcDependents.Init();
	apcDependents.InsertArrayAfterEnd(&apcAll);
	cKillOrder.Init(&apcDependents);
	papcNes = cKillOrder.Calculate();

	//Every Object is going, so no Free() may reach one through a weak reference.
	ClearWeakFroms(&apcAll);
	FreeInternal(&apcDependents);
	FreeInternal(papcNes);
	DoneKill(&apcAll);

	cKillOrder.Kill();
	apcDependents.Kill();

	if (bDeallocate)
	{
		KillObjects(&apcAll);
	}
	else
	{
		mcMemory.FreeObjects(&apcAll);
	}

	papcRemaining = mcRemovalContext.Done();
	while (papcRemaining != NULL)
	{
		if (papcRemaining->IsNotEmpty())
		{
			RemoveBatch(papcRemaining);
		}
		papcRemaining = mcRemovalContext.Done();
	}

	apcAll.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The weak references to each object (and to each object embedded in it)
// become NULL, before any Free() of the batch runs.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::ClearWeakFroms(CArrayBaseObjectPtr* papcObjectPts)
{
	size	i;
	size	iNumElements;

	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		ClearWeakFroms(*papcObjectPts->Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::ClearWeakFroms(CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	size	i;
	size	uiNumEmbedded;

	if ((pcObject->GetFlags() & OBJECT_FLAGS_WEAKLY_HELD) == 0)
	{
		return;
	}
	uiNumEmbedded = pcObject->NumEmbedded();
	for (i = 0; i < uiNumEmbedded; i++)
	{
		mcWeakFroms.Clear(pcObject->GetEmbeddedObject(i));
	}
	pcObject->SetFlag(OBJECT_FLAGS_WEAKLY_HELD, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The flag is the embedding container's, so the free path finds it.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::AddWeakFrom(CEmbeddedObject* pcObject, CWeakHolder* pcHolder, size uiSlot)
{
	OBJECTS_INSIDE();

	mcWeakFroms.Add(pcObject, pcHolder, uiSlot);
	pcObject->GetEmbeddingContainer()->SetFlag(OBJECT_FLAGS_WEAKLY_HELD, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::MoveWeakFroms(CEmbeddedObject* pcFrom, CEmbeddedObject* pcTo)
{
	OBJECTS_INSIDE();

	if (mcWeakFroms.NumWeakFroms(pcFrom) > 0)
	{
		mcWeakFroms.Move(pcFrom, pcTo);
		pcTo->GetEmbeddingContainer()->SetFlag(OBJECT_FLAGS_WEAKLY_HELD, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::RemoveWeakFrom(CEmbeddedObject* pcObject, CWeakHolder* pcHolder, size uiSlot)
{
	OBJECTS_INSIDE();

	return mcWeakFroms.Remove(pcObject, pcHolder, uiSlot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWeakFroms* CObjects::GetWeakFroms(void)
{
	return &mcWeakFroms;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::DoneKill(CArrayBaseObjectPtr* papcObjectPts)
{
	size			i;
	CBaseObject*	pcBaseObject;
	size			iNumElements;

	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pcBaseObject = (CBaseObject*)(*papcObjectPts->Get(i));
		pcBaseObject->DoneKill(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::FreeInternal(CArrayBaseObjectPtr* papcObjectPts)
{
	size			i;
	CBaseObject*	pcBaseObject;
	size			iNumElements;

	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pcBaseObject = (CBaseObject*)(*papcObjectPts->Get(i));
		pcBaseObject->FreeInternal();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::RemoveAllPointerTos(CArrayBaseObjectPtr* papcObjectPts)
{
	size			i;
	size			iNumElements;
	CBaseObject*	pcKilled;

	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pcKilled = *papcObjectPts->Get(i);
		pcKilled->ClearPointerTos(false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::RemoveAllHeapFroms(CArrayBaseObjectPtr* papcObjectPts)
{
	//Must be called after RemoveAllPointerTos.  Any heap froms left are from objects not being killed with these, whose
	//pointers to these must be cleared, or from objects killed with these (they don't unlink from each other), whose
	//pointers are cleared already.

	size			i;
	size			iNumElements;
	CBaseObject*	pcKilled;

	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pcKilled = *papcObjectPts->Get(i);
		pcKilled->RemoveAllHeapFroms();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::KillObjects(CArrayBaseObjectPtr* papcObjectPts)
{
	size				i;
	CBaseObject*		pcBaseObject;
	size				iNumElements;
	CArrayUnknownPtr	cArray;
	CUnknown**			pvData;

	if (papcObjectPts->IsNotEmpty())
	{
		iNumElements = papcObjectPts->NumElements();
		for (i = 0; i < iNumElements; i++)
		{
			pcBaseObject = (*papcObjectPts->Get(i));
			mcMemory.FreeObject(pcBaseObject);
		}

		pvData = (CUnknown**)papcObjectPts->GetData();
		cArray.Fake(pvData, iNumElements);
		mpcUnknownsAllocatingFrom->RemoveInKill(&cArray);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Flush before free: a dirty stored object is saved before it is freed,
// so freeing never loses a change the database can still reach (its
// holders may be in the database only).  Objects that never reached the
// database are freed without saving.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SaveStoredDirty(CArrayBaseObjectPtr* papcObjectPts)
{
	size					i;
	size					iNumElements;
	size					iIndex;
	lsize					uiHeld;
	CBaseObject*			pcBaseObject;
	CArrayBaseObjectPtr		apcSorted;

	if (!mpcDataConnection)
	{
		return;
	}

	uiHeld = maoiHeldByRecord.NumElements();
	iNumElements = papcObjectPts->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pcBaseObject = *papcObjectPts->Get(i);
		if (pcBaseObject->IsDirty() && (pcBaseObject->IsStored() || pcBaseObject->IsHeldByRecord()))
		{
			SaveAsFreed(pcBaseObject);
		}
	}

	if (uiHeld == maoiHeldByRecord.NumElements())
	{
		return;
	}

	//Those saved point at objects that were never stored.  One being freed with them is saved now, and what it points
	//at after it; the next flush saves the rest.
	apcSorted.Init();
	apcSorted.InsertArrayAfterEnd(papcObjectPts);
	apcSorted.QuickSort(ComparePtrPtr);
	for (; uiHeld < maoiHeldByRecord.NumElements(); uiHeld++)
	{
		pcBaseObject = GetFromMemory(maoiHeldByRecord.GetValue(uiHeld));
		if ((pcBaseObject != NULL) && pcBaseObject->IsDirty() && apcSorted.FindInSorted(&pcBaseObject, ComparePtrPtr, &iIndex))
		{
			SaveAsFreed(pcBaseObject);
		}
	}
	apcSorted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::SaveAsFreed(CBaseObject* pcObject)
{
	pcObject->SetDirty(false);
	if (!ForceSave(pcObject))
	{
		gcLogger.Error2(__METHOD__, " Could not save object [", IndexToString(pcObject->GetIndex()), "] before freeing it.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::RemoveBatch(CArrayBaseObjectPtr* papcObjectPts)
{
	OBJECTS_INSIDE();

	//Done (marked freed) before Free, unlike a single Kill: the pointers the objects' Free changes then don't start
	//distance walks through objects that are going anyway (the walks skip freed objects).  With a batch of thousands
	//sharing an object that's the difference between linear and quadratic (TestDistToRootUpdateFreeBatchSpeed).  The
	//destruction callback is called before Free.
	SaveStoredDirty(papcObjectPts);
	DoneKill(papcObjectPts);
	ClearWeakFroms(papcObjectPts);
	FreeInternal(papcObjectPts);
	RemoveAllPointerTos(papcObjectPts);
	RemoveAllHeapFroms(papcObjectPts);
	KillObjects(papcObjectPts);
}


//////////////////////////////////////////////////////////////////////////
//
// The objects were found dead by a thread that isn't the home thread.  They are made unreachable now, which is all
// that can't wait: marked freed (the distance walks pass over them, and over their pointers to what is still alive),
// their weak references NULLed, saved if they are dirty and stored, and taken out of memory's indexes so that nothing
// is given them by index or by name.  Their Free(), and the rest of freeing them, is the home thread's (Collect).
// They are freed as one batch however many batches they were found in: marked as they are, they are each other's
// "freed with this".
//
// They are put in the list before they are made unreachable: if there is no memory for that (false) they stay in the
// object system, held by nothing, and are freed when it is killed.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::WaitToBeFreed(CArrayBaseObjectPtr* papcObjectPts)
{
	OBJECTS_INSIDE();

	size			i;
	size			uiNumElements;
	CBaseObject*	pcBaseObject;

	uiNumElements = papcObjectPts->NumElements();
	if (uiNumElements == 0)
	{
		return true;
	}

	SaveStoredDirty(papcObjectPts);
	if (!AddWaitingToBeFreed(papcObjectPts))
	{
		gcLogger.Error2(__METHOD__, " No memory for the objects waiting to be freed: these won't be freed until the object system is killed.", NULL);
		return false;
	}

	for (i = 0; i < uiNumElements; i++)
	{
		pcBaseObject = papcObjectPts->GetPtr(i);
		pcBaseObject->SetFlag(OBJECT_FLAGS_FREED, true);
	}
	ClearWeakFroms(papcObjectPts);
	for (i = 0; i < uiNumElements; i++)
	{
		mcMemory.RemoveIdentifiers(papcObjectPts->GetPtr(i));
	}

	ObjectsFreesWaiting(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the objects to those waiting to be freed: to the last part of the list, all of them, or to a new part if that
// would have more than half of what one array can hold (the array rounds up what it allocates).  Only where a size is
// 16 bits is there ever a second part.  False, with the list as it was, if there is no memory for them.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::AddWaitingToBeFreed(CArrayBaseObjectPtr* papcObjectPts)
{
	CArrayBaseObjectPtr*	papcPart;
	size					uiNumElements;
	size					uiMaxElements;

	uiMaxElements = MAX_SIZE / sizeof(CBaseObject*) / 2;
	uiNumElements = papcObjectPts->NumElements();
	if (maapcWaitingToBeFreed.IsNotEmpty())
	{
		papcPart = maapcWaitingToBeFreed.Tail();
		if ((papcPart->NumElements() < uiMaxElements) && (uiNumElements <= uiMaxElements - papcPart->NumElements()))
		{
			return papcPart->InsertArrayAfterEnd(papcObjectPts) != NULL;
		}
	}

	papcPart = maapcWaitingToBeFreed.Add();
	if (papcPart == NULL)
	{
		return false;
	}
	papcPart->Init();
	if (papcPart->InsertArrayAfterEnd(papcObjectPts) == NULL)
	{
		papcPart->Kill();
		maapcWaitingToBeFreed.RemoveTail();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the objects other threads found dead.  The home thread does this whenever it takes the object system's lock
// (so by the time it is in here the taking of the lock has usually done it), and its tick can call it (ObjectsCollect)
// so that they don't wait on its next use of an object.
//
// The parts of the list are freed in the order they were found in.  Nothing alive points at an object that was found
// dead, so an object is never found dead before one it is needed by (a Nes pointer), and is in the same part or a
// later one.  All the parts are queued before any object is freed: a Free() that lets go of an object in a later part
// finds it dead again, and the removal context must know of it already, so that it isn't freed twice.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::Collect(void)
{
	OBJECTS_WRITE();

	CArrayWaitingToBeFreed	aapcDead;
	CArrayBaseObjectPtr		apcNone;
	CArrayBaseObjectPtr*	papcPart;
	size					i;
	size					j;

	if (maapcWaitingToBeFreed.IsEmpty() || !IsHomeThread() || mcRemovalContext.IsBusy())
	{
		return;
	}

	//More can be found dead while these are freed (a Free() runs anything): they wait for the next time.
	aapcDead.TakeFrom(&maapcWaitingToBeFreed);
	ObjectsFreesWaiting(false);

	//They are freed as any batch is, which marks each object freed as its turn comes (those that others need to be
	//there are freed in a batch after them, and must not look freed while the others unlink from them).  The mark
	//they waited under has done its work: this thread holds the lock until they are gone.
	for (i = 0; i < aapcDead.NumElements(); i++)
	{
		papcPart = aapcDead.Get(i);
		for (j = 0; j < papcPart->NumElements(); j++)
		{
			papcPart->GetPtr(j)->SetFlag(OBJECT_FLAGS_FREED, false);
		}
	}

	//With a removal under way, of nothing, RemoveInKillOrder only queues them.
	apcNone.Init();
	mcRemovalContext.Start(&apcNone);
	for (i = 0; i < aapcDead.NumElements(); i++)
	{
		papcPart = aapcDead.Get(i);
		RemoveInKillOrder(papcPart);
		papcPart->Kill();
	}
	aapcDead.Kill();
	RemoveQueued(mcRemovalContext.Done());
	apcNone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The main object system's home is the thread that called ObjectsInit; a
// worker's own object system's is the worker.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::IsHomeThread(void)
{
	return mbWorker ? (ObjectsOwn() == this) : ObjectsIsHomeThread();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::IsWorker(void)
{
	return mbWorker;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a hollow loaded now forwards: another thread may have read a
// pointer to it in operator-> and not yet asked it for its object.  With
// no other thread registered it is freed at once, as on one thread.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::MustForward(void)
{
	return IsObjectsLocking() && (ObjectsNumThreads() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// pcHollow, loaded as pcObject (and everything that pointed to it now
// pointing to pcObject), is kept until no thread can still ask it for its
// object: it answers with pcObject.  A pointer to one of its embedded
// hollows that pcObject has no place for is cleared now, as the hollow's
// Kill would clear it.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::Forward(CHollowObject* pcHollow, CBaseObject* pcObject)
{
	CBaseObject*		pcBaseHollow;
	SForwardingHollow*	psForwarder;

	pcBaseHollow = pcHollow;
	pcBaseHollow->RemoveAllStackFroms();
	pcBaseHollow->RemoveAllHeapFroms();

	//Not attached to the root (nothing points to it), so a pointer pointed at it once it forwards can't be by a
	//reader: it is a writer's, which points it at pcObject instead (Forwarded).
	pcBaseHollow->SetDistToRoot(UNATTACHED_DIST_TO_ROOT);

	psForwarder = masForwarders.Add();
	psForwarder->pcHollow = pcHollow;
	psForwarder->pcObject = pcObject;
	psForwarder->bPointed = !IsLoading();
	guiObjectsForwarders++;
}


//////////////////////////////////////////////////////////////////////////
//
// What pcHollow was loaded as, if it forwards; otherwise NULL.  If the load
// failed it is the hollow put in its place, or what that was loaded as
// since, which is forwarded later.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetForwarded(CHollowObject* pcHollow)
{
	SForwardingHollow*	psForwarder;
	CBaseObject*		pcObject;
	size				i;

	pcObject = NULL;
	for (i = 0; i < masForwarders.NumElements(); i++)
	{
		psForwarder = masForwarders.Get(i);
		if ((psForwarder->pcHollow == pcHollow) || ((pcObject != NULL) && (psForwarder->pcHollow == pcObject)))
		{
			pcObject = psForwarder->pcObject;
		}
	}
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// What pcObject was loaded as, if it is a forwarding hollow (or a hollow
// embedded in one); otherwise pcObject.  A pointer is about to be pointed
// at it by a thread that read it before the load, from a collection's
// element say, and must be pointed at what it stands for instead.
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CObjects::Forwarded(CEmbeddedObject* pcObject)
{
	OBJECTS_INSIDE();

	CBaseObject*	pcContainer;
	CBaseObject*	pcLoaded;

	if (masForwarders.IsEmpty() || !pcObject->IsHollow())
	{
		return pcObject;
	}
	pcContainer = pcObject->GetEmbeddingContainer();
	pcLoaded = GetForwarded((CHollowObject*)pcContainer);
	if (pcLoaded == NULL)
	{
		return pcObject;
	}
	return pcLoaded->GetEmbeddedObject(pcContainer->GetEmbeddedIndex(pcObject));
}


//////////////////////////////////////////////////////////////////////////
//
// A thread that read a pointer to a hollow before it was loaded asks it
// for its object without coming into the object system in between, and
// asks it under the lock (Dehollow(CHollowObject*)).  So once every other
// thread has come in since a mark (taken the lock, or read) none can still
// be about to ask a hollow that was forwarding at the mark: those go.  The
// rest are marked now, for the next time.  With no other thread registered
// they all go.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::FreeForwarders(void)
{
	OBJECTS_WRITE();

	if (!IsHomeThread() || mcRemovalContext.IsBusy() || IsLoading())
	{
		return;
	}
	FreeForwardersInside(ObjectsNumThreads() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Round the reading of a record, or of a file's objects.  An object takes
// its hollow's place before its fields are read, but with other threads
// registered what pointed to the hollow goes on doing so until the load
// ends: operator-> takes no lock, so a thread that followed a pointer to
// the object would see it half loaded.  The hollow it finds instead waits
// for the lock, and answers with the object, whole.
//
// The number of hollows forwarding, for LoadEnds: a load inside another
// (an object's Load that uses a stored object) ends its own.
//
//////////////////////////////////////////////////////////////////////////
size CObjects::LoadBegins(void)
{
	OBJECTS_INSIDE();

	muiLoading++;
	return masForwarders.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The load that began with uiForwarders hollows forwarding has ended, well
// or not: what pointed to each hollow loaded since points to what it was
// loaded as (or, if that couldn't be read, to the hollow put in its place).
//
//////////////////////////////////////////////////////////////////////////
void CObjects::LoadEnds(size uiForwarders)
{
	OBJECTS_INSIDE();

	size	i;

	for (i = uiForwarders; i < masForwarders.NumElements(); i++)
	{
		PointForwarded(masForwarders.Get(i));
	}
	muiLoading--;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject, which a hollow has been loaded as by a load still under way,
// is about to be freed with nothing in its place: what still points to the
// hollow points to pcObject, which clears it.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::LoadedGoes(CBaseObject* pcObject)
{
	size	i;

	for (i = 0; IsLoading() && (i < masForwarders.NumElements()); i++)
	{
		if (masForwarders.Get(i)->pcObject == pcObject)
		{
			PointForwarded(masForwarders.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Points what still points to psForwarder's hollow to what the hollow was
// loaded as, once.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::PointForwarded(SForwardingHollow* psForwarder)
{
	CObjectRemapFrom	cRemapper;
	CBaseObject*		pcHollow;

	if (!psForwarder->bPointed)
	{
		pcHollow = psForwarder->pcHollow;
		cRemapper.PointFroms(pcHollow, psForwarder->pcObject);
		psForwarder->bPointed = true;

		//A distance worked out meanwhile may have come to it by a pointer: it isn't attached (Forward).
		pcHollow->SetDistToRoot(UNATTACHED_DIST_TO_ROOT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a load is under way on the thread that holds the lock.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::IsLoading(void)
{
	return muiLoading != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// bAll: every one, as no other thread uses objects.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::FreeForwardersInside(bool bAll)
{
	CArrayBaseObjectPtr		apcHollows;
	size					uiFree;
	size					i;

	//The count of every object system's forwarders isn't touched by one that has none (a worker's never has).
	if (masForwarders.IsEmpty())
	{
		return;
	}

	if (bAll)
	{
		uiFree = masForwarders.NumElements();
	}
	else if (muiForwardersMarked == 0)
	{
		uiFree = 0;
	}
	else if (ObjectsThreadsAllInSinceMark())
	{
		uiFree = muiForwardersMarked;
	}
	else
	{
		return;
	}

	//Taken out first: a Kill runs callbacks.  Each is as a loaded hollow was freed before it forwarded.
	apcHollows.Init();
	for (i = 0; i < uiFree; i++)
	{
		apcHollows.Add(masForwarders.Get(i)->pcHollow);
	}
	masForwarders.RemoveRange(0, uiFree);
	guiObjectsForwarders -= uiFree;
	muiForwardersMarked = masForwarders.NumElements();
	if (muiForwardersMarked > 0)
	{
		ObjectsThreadsMarkWaysIn();
	}

	for (i = 0; i < uiFree; i++)
	{
#ifdef _DEBUG
		//Nothing may point to a forwarder (Forwarded): its Kill would leave such a pointer NULL.
		if (apcHollows.GetPtr(i)->HasHeapFroms() || apcHollows.GetPtr(i)->HasStackFroms())
		{
			gcLogger.Error2(__METHOD__, " A forwarding hollow is pointed to as it is freed.", NULL);
		}
#endif // _DEBUG
		apcHollows.GetPtr(i)->KillInternal(true, true);
	}
	apcHollows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjects::NumForwarders(void)
{
	OBJECTS_READ();

	return masForwarders.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Evicting everything in memory puts hollows in place of objects under any thread using them: it is done between the
// other threads' work, and refused while any of them holds a stack pointer (in its table, or, as a Debug build knows,
// on an object).
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateNoOtherThreadHolds(const char* szMethod)
{
	size	uiHeld;

	if (!IsObjectsLocking())
	{
		return true;
	}

	uiHeld = mpcStackPointers->NumOnOtherThreads(CurrentThreadId()) + ThreadStackFromsNumOnOtherThreads();
	if (uiHeld > 0)
	{
		return gcLogger.Error2(szMethod, " Cannot put hollows in place of objects while other threads hold [", SizeToString(uiHeld), "] stack pointers to objects.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Putting a hollow in place of pcObject (the Kill of a stored object that
// is still held) takes it from under any other thread holding it: refused
// while one does.  Another thread's stack pointers to an object attached
// to the root are in that thread's table; those on the object are the
// home thread's, so are another's unless this is the home thread.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateNoOtherThreadHolds(const char* szMethod, CBaseObject* pcObject)
{
	CEmbeddedObject*	pcEmbedded;
	size				i;
	bool				bHome;

	if (!IsObjectsLocking())
	{
		return true;
	}

	bHome = IsHomeThread();
	for (i = 0; i < pcObject->NumEmbedded(); i++)
	{
		pcEmbedded = pcObject->GetEmbeddedObject(i);
		if (ThreadStackFromsHasOnAnotherThread(pcEmbedded) || (!bHome && (pcEmbedded->GetFirstStackFrom() != NULL)))
		{
			return gcLogger.Error2(szMethod, " Cannot take {", ObjectToString(pcObject), "} out of memory: other threads hold stack pointers to it.", NULL);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CObjects::NumWaitingToBeFreed(void)
{
	OBJECTS_READ();

	size	i;
	lsize	uiNumWaiting;

	uiNumWaiting = 0;
	for (i = 0; i < maapcWaitingToBeFreed.NumElements(); i++)
	{
		uiNumWaiting += maapcWaitingToBeFreed.Get(i)->NumElements();
	}
	return uiNumWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ForceSave(CBaseObject* pcObject)
{
	OBJECTS_WRITE();

	bool							bResult;
	CInternalObjectSerialiser		cSerialiser;
	CBaseObject*					pcEmbeddingContainer;

	if (!pcObject)
	{
		return gcLogger.Error2(__METHOD__, " Cannot Save object [NULL].", NULL);
	}
	if (!mpcDataConnection)
	{
		CChars	sz;

		sz.Init();
		pcObject->PrintIdentifier(&sz);
		gcLogger.Error2(__METHOD__, " Cannot save object [", sz.Text(), "], Objects has data connection [NULL].", NULL);
		sz.Kill();
		return false;
	}

	ReturnOnFalse(CheckSchema());
	pcEmbeddingContainer = pcObject->GetEmbeddingContainer();

	//A class new to the store joins its schema, which is written before the first record that needs it.  A stack's
	//writable layer is given the schema before its first record too, so that each layer holds the schema its records
	//were written with, which the evolver reads them by once the layers under it are evolved.
	ReturnOnFalse(mcSchema.AddObjectClasses(pcEmbeddingContainer, &mbSchemaChanged));
	if (!mbSchemaInWritable && (mpcDataConnection->NumLayers() > 1))
	{
		mbSchemaChanged = true;
	}

	//The holders of what is saved, and what it points at, are saved with it only by a flush.  Said before anything is
	//written, so that the connection can tell what was there already.
	mpcDataConnection->SetWorldState(WS_Partial);
	if (mbSchemaChanged)
	{
		ReturnOnFalse(WriteSchema());
	}

	cSerialiser.Init(this, mpcDataConnection, &mcSchema);
	bResult = cSerialiser.Write(pcEmbeddingContainer);
	cSerialiser.Kill();

	if (bResult)
	{
		pcEmbeddingContainer->SetStored(true);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A record being written points at pcObject.  If it was never stored it is
// marked, so that it is saved too, by the flush under way or the next, or
// as it is freed: no record in a commit points at an object that has none.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::HeldByRecord(CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	OIndex	oi;

	if (pcObject->IsStored() || pcObject->IsHeldByRecord() || pcObject->IsTransient() || pcObject->IsHollow() || (pcObject->GetObjectsThisIn() != this))
	{
		return;
	}

	pcObject->SetHeldByRecord(true);
	pcObject->SetDirty(true);
	oi = pcObject->GetIndex();
	maoiHeldByRecord.Add(oi);
}


//////////////////////////////////////////////////////////////////////////
//
// Into memory by index, and by name too if it has one (see
// CNamedIndexedObjects::Add).
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::AddIntoMemory(CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	bool	bResult;

	bResult = mcMemory.Add(pcObject);
	if (bResult)
	{
		LOG_OBJECT_ALLOCATION(pcObject);
		mAllocationCallback(pcObject);
	}
	else
	{
		LOG_OBJECT_ALLOCATION_FAILURE(pcObject->ClassName(), pcObject->GetIndex(), pcObject->GetName());
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRoot> CObjects::Root(void)
{
	OBJECTS_WRITE();

	Ptr<CRoot>	pRoot;

	pRoot = GetRoot();
	if (pRoot.IsNull())
	{
		pRoot = Malloc<CRoot>(LT_Persistent, ROOT_NAME);
		if (pRoot.IsNull())
		{
			gcLogger.Error2(__METHOD__, " Could not allocate the root.", NULL);
			return pRoot;
		}
		pRoot->Init();
	}
	return pRoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFreeObjects> CObjects::FreeObjects(void)
{
	OBJECTS_WRITE();

	Ptr<CFreeObjects>	pFree;
	Ptr<CRoot>			pRoot;

	pRoot = Root();
	if (pRoot.IsNull())
	{
		return NULL;
	}

	pFree = Get(FREE_OBJECTS_NAME);
	if (pFree.IsNull())
	{
		pFree = Malloc<CFreeObjects>(LT_Persistent, FREE_OBJECTS_NAME);
		if (pFree.IsNull())
		{
			gcLogger.Error2(__METHOD__, " Could not allocate the free objects.", NULL);
			return pFree;
		}
		pFree->Init();

		pRoot->Add(pFree);
	}
	return pFree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::AddFreeObject(CPointer& p)
{
	OBJECTS_WRITE();

	Ptr<CFreeObjects>	pFree;

	pFree = FreeObjects();
	if (pFree.IsNull())
	{
		return NULL;
	}
	return pFree->Add(p);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::RemoveFreeObject(CBaseObject* pcObject)
{
	OBJECTS_WRITE();

	return FreeObjects()->Remove(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjects::NumFreeObjects(void)
{
	OBJECTS_READ();

	Ptr<CFreeObjects>	pFree;

	pFree = Get(FREE_OBJECTS_NAME);
	if (pFree.IsNull())
	{
		return 0;
	}
	else
	{
		return pFree->NumObjects();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRoot> CObjects::GetRoot(void)
{
	if (!mbInitialised)
	{
		gcLogger.Error2(__METHOD__, " CObjects is not initialised.", NULL);
		return Null();
	}
	return Get(ROOT_NAME);
}


//////////////////////////////////////////////////////////////////////////
//
// The object with index oi, loaded: from memory (a hollow there is
// loaded) or from the database.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::Get(OIndex oi)
{
	OBJECTS_WRITE();

	CPointer	pObject;

	pObject = GetPossiblyHollow(oi);
	pObject.Dereference();
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The object with index oi as it is: a hollow in memory is left hollow
// (looking at it doesn't load it; using it through a Ptr does).
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::GetPossiblyHollow(OIndex oi)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	CPointer		pObject;

	pcObject = mcMemory.Get(oi);
	if (pcObject == NULL)
	{
		pcObject = GetFromDatabase(oi);
	}
	pObject.AssignObjectInside(pcObject);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The object named szObjectName, loaded: from memory (a hollow there is
// loaded), the database or the sources.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::Get(const char* szObjectName)
{
	OBJECTS_WRITE();

	CPointer	pObject;

	pObject = GetPossiblyHollow(szObjectName);
	pObject.Dereference();
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The object named szObjectName as it is: a hollow in memory is left
// hollow (looking at it doesn't load it; using it through a Ptr does).
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::GetPossiblyHollow(const char* szObjectName)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	CPointer		pObject;

	pcObject = GetFromMemory(szObjectName);
	if (pcObject == NULL)
	{
		pcObject = GetFromDatabase(szObjectName);
	}
	if (pcObject == NULL)
	{
		pcObject = GetFromSources(szObjectName);
	}
	pObject.AssignObjectInside(pcObject);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetFromMemory(OIndex oi)
{
	return mcMemory.Get(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetFromMemory(const char* szObjectName)
{
	return mcMemory.Get(szObjectName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetFromDatabase(OIndex oi)
{
	CInternalObjectDeserialiser		cDeserialiser;
	CBaseObject*					pcBaseObject;

	if ((mpcDataConnection == NULL) || !CheckSchema() || !mpcDataConnection->Contains(oi))
	{
		return NULL;
	}

	cDeserialiser.Init(this, mpcDataConnection, &mcMemory);
	pcBaseObject = cDeserialiser.Read(oi);
	cDeserialiser.Kill();

	if ((pcBaseObject != NULL) && (pcBaseObject->GetIndex() != oi))
	{
		//The record is corrupt.  What was read is in memory under its own index: it goes again.
		gcLogger.Error2(__METHOD__, " Requested object with index [", IndexToString(oi), "] but object had index [", IndexToString(pcBaseObject->GetIndex()), "].", NULL);
		pcBaseObject->Kill();
		return NULL;
	}
	return pcBaseObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetFromDatabase(const char* szObjectName)
{
	CInternalObjectDeserialiser		cDeserialiser;
	CBaseObject*					pcObject;

	if ((mpcDataConnection == NULL) || !CheckSchema())
	{
		return NULL;
	}

	cDeserialiser.Init(this, mpcDataConnection, &mcMemory);
	pcObject = cDeserialiser.Read(szObjectName);
	cDeserialiser.Kill();
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a source has an object of this name, which it would convert if
// the object was asked for.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::SourcesContain(const char* szObjectName)
{
	OBJECTS_INSIDE();

	return mcSource.GetSource(szObjectName) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetFromSources(const char* szObjectName)
{
	CObjectSource*	pcSource;
	CBaseObject*	pcObject;
	CChars			szName;

	pcSource = mcSource.GetSource(szObjectName);
	if (pcSource)
	{
		//szObjectName can be a hollow's name, freed when the hollow is replaced during the conversion.
		szName.Init(szObjectName);
		pcObject = pcSource->Convert(szName.Text());

		//Every converted object must be named what it was asked for: objects in the Codabase reference it by that name.
		if ((pcObject != NULL) && !pcObject->IsNamed(szName.Text()))
		{
			gcLogger.Error2(__METHOD__, " Object converted from source [", szName.Text(), "] is not named [", szName.Text(), "].", NULL);
			pcObject->Kill();
			pcObject = NULL;
		}
		szName.Kill();
		return pcObject;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Under the index lock alone: a worker taking a block doesn't wait for
// the object system's writers, only for another index being handed out.
// With it held no other index comes between them: they are in a row.
//
//////////////////////////////////////////////////////////////////////////
OIndex CObjects::ReserveIndexes(size uiCount)
{
	OIndex	oiFirst;
	size	i;

	mcIndexLock.Lock();
	oiFirst = NextIndex();
	for (i = 1; i < uiCount; i++)
	{
		NextIndex();
	}
	mcIndexLock.Unlock();
	return oiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// While the locking is on, workers take blocks from the main object
// system's sequence too.  A worker's own sequence is its alone.
//
//////////////////////////////////////////////////////////////////////////
OIndex CObjects::GetNextIndex(void)
{
	if (OBJECTS_SELDOM(IsObjectsLocking()) && !mbWorker)
	{
		return ReserveIndexes(1);
	}
	return NextIndex();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CObjects::NextIndex(void)
{
	if (mpcSequenceConnection)
	{
		return mpcSequenceConnection->GetNext();
	}
	else
	{
		return INVALID_O_INDEX;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::TestGetFromMemory(const char* szName)
{
	OBJECTS_WRITE();

	CPointer	pObject;

	pObject.AssignObjectInside(GetFromMemory(szName));
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::TestGetFromMemory(OIndex oi)
{
	OBJECTS_WRITE();

	CPointer	pObject;

	pObject.AssignObjectInside(GetFromMemory(oi));
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the objects in memory are of the class szClassName: for a
// test of what was made or freed.
//
//////////////////////////////////////////////////////////////////////////
size CObjects::TestNumInMemory(const char* szClassName)
{
	SIndexesIterator	sIter;
	OIndex				oi;
	CPointer			p;
	size				uiCount;

	uiCount = 0;
	oi = StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		p = TestGetFromMemory(oi);
		if (StringCompare(p->ClassName(), szClassName) == 0)
		{
			uiCount++;
		}
		oi = IterateMemory(&sIter);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The object (szObject: its index or name) a pointer refers to isn't in
// szWhere.  It should be: a programming error somewhere, say an object
// destroyed by hand.
//
//////////////////////////////////////////////////////////////////////////
static void LogPointedToMissing(const char* szMethod, const char* szObject, const char* szWhere)
{
	gcLogger.Error2(szMethod, " Object [", szObject, "] a pointer refers to is not in ", szWhere, ".", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::Dehollow(OIndex oi)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;

	pcObject = GetFromDatabase(oi);
	if ((pcObject == NULL) && (mpcDataConnection != NULL) && !mpcDataConnection->Contains(oi))
	{
		LogPointedToMissing(__METHOD__, IndexToString(oi), "the database");
	}
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The object pcHollow stands for (CHollowObject::Dehollow, for a pointer
// to it): loaded now, or if it has been loaded already while another
// thread read the pointer, what it was loaded as.  Nothing of pcHollow's
// that a load changes is read before the lock is held.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::Dehollow(CHollowObject* pcHollow)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;

	if (!masForwarders.IsEmpty())
	{
		pcObject = GetForwarded(pcHollow);
		if (pcObject != NULL)
		{
#ifdef _DEBUG
			//The pointer read is the one the load pointed at pcObject, which holds it: still in memory.
			if ((pcHollow->IsNamed() ? GetFromMemory(pcHollow->GetName()) : GetFromMemory(pcHollow->GetIndex())) != pcObject)
			{
				gcLogger.Error2(__METHOD__, " A hollow was asked for the object it was loaded as once that object had gone.", NULL);
			}
#endif // _DEBUG
			//The load failed: it is tried again, as it is for a pointer to the hollow put in its place.
			return pcObject->IsHollow() ? pcObject->Dehollow() : pcObject;
		}
	}

	if (pcHollow->IsNamed())
	{
		return Dehollow(pcHollow->GetName());
	}
	return Dehollow(pcHollow->GetIndex());
}


//////////////////////////////////////////////////////////////////////////
//
// Loads the object a hollow named szObjectName stands for, from the
// database or a source.  An object already in memory isn't looked for.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::Dehollow(const char* szObjectName)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	CChars			szName;

	//szObjectName is the hollow's name: the hollow is freed when it is replaced by the loaded object.
	szName.Init(szObjectName);
	pcObject = GetFromDatabase(szName.Text());
	if (pcObject == NULL)
	{
		pcObject = GetFromSources(szName.Text());
	}

	if ((pcObject == NULL) && (mpcDataConnection != NULL) && !mpcDataConnection->Contains(szName.Text()))
	{
		LogPointedToMissing(__METHOD__, szName.Text(), "the database or a source");
	}
	szName.Kill();
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Contains(const char* szObjectName)
{
	OBJECTS_READ();

	//This does not check mcSources intentionally.
	if (mcMemory.Get(szObjectName) != NULL)
	{
		return true;
	}
	if (mpcDataConnection == NULL)
	{
		return false;
	}
	return mpcDataConnection->Contains(szObjectName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Contains(OIndex oi)
{
	OBJECTS_READ();

	//This does not check mcSources intentionally.
	if (mcMemory.Get(oi) != NULL)
	{
		return true;
	}
	if (mpcDataConnection == NULL)
	{
		return false;
	}
	return mpcDataConnection->Contains(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Remove(CArrayBaseObjectPtr* papcKilled)
{
	return Remove(papcKilled, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::Remove(CArrayBaseObjectPtr* papcKilled, CArrayBaseObjectPtr* papcKilledAfter)
{
	OBJECTS_WRITE();

	//Both batches are registered with the removal context before anything is freed.
	//Freeing the objects in papcKilled can cause other objects to be removed (e.g. RemoveFreeObject) and the removal context must already know about the objects in papcKilledAfter so they are not killed twice.

	CArrayBaseObjectPtr*	papcBatch;
	bool					bKilledAfter;

	bKilledAfter = (papcKilledAfter != NULL) && papcKilledAfter->IsNotEmpty();
	if (papcKilled->IsEmpty() && !bKilledAfter)
	{
		return true;
	}

	//Only the home thread frees: an object's Free(), and what it frees, belong to the thread the objects were made
	//for.  Another thread leaves what it found dead for it.
	if (!IsHomeThread())
	{
		if (!WaitToBeFreed(papcKilled))
		{
			return false;
		}
		return !bKilledAfter || WaitToBeFreed(papcKilledAfter);
	}

	//A removal already under way frees these when it gets to them.
	if (mcRemovalContext.IsBusy())
	{
		if (papcKilled->IsNotEmpty())
		{
			mcRemovalContext.Push(papcKilled);
		}
		if (bKilledAfter)
		{
			mcRemovalContext.Push(papcKilledAfter);
		}
		return true;
	}

	papcBatch = mcRemovalContext.Start(papcKilled);
	if (bKilledAfter)
	{
		mcRemovalContext.Push(papcKilledAfter);
	}
	return RemoveQueued(papcBatch);
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the removal's batches, papcBatch then those queued on the removal
// context, those queued while they are freed too.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::RemoveQueued(CArrayBaseObjectPtr* papcBatch)
{
	OBJECTS_INSIDE();

	while (papcBatch != NULL)
	{
		if (papcBatch->IsNotEmpty())
		{
			if (!ValidateNoEmbedded(papcBatch))
			{
				mcRemovalContext.Clear();
				return false;
			}
			RemoveBatch(papcBatch);
		}
		papcBatch = mcRemovalContext.Done();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CObjects::Null(void)
{
	CPointer	pObject;
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjects::NumMemoryIndexes(void) const
{
	OBJECTS_READ();

	return mcMemory.NumIndexed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjects::NumMemoryNames(void) const
{
	OBJECTS_READ();

	return mcMemory.NumNames();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CObjects::NumDatabaseIndexes(void) const
{
	OBJECTS_READ();

	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	int64					iCount;

	if (mpcDataConnection == NULL)
	{
		return 0;
	}

	iCount = 0;
	oi = mpcDataConnection->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		if (oi < FIRST_RESERVED_O_INDEX)
		{
			iCount++;
		}
		oi = mpcDataConnection->IndexIterate(&sIter, NULL, NULL, 0);
	}

	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CObjects::NumDatabaseNames(void) const
{
	OBJECTS_READ();

	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	int64					iCount;
	bool					bExists;

	if (mpcDataConnection == NULL)
	{
		return 0;
	}

	iCount = 0;
	bExists = mpcDataConnection->StartNameIteration(&sIter, NULL, &oi);
	while (bExists)
	{
		if (oi < FIRST_RESERVED_O_INDEX)
		{
			iCount++;
		}
		bExists = mpcDataConnection->NameIterate(&sIter, NULL, &oi);
	}

	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSequenceConnection* CObjects::GetIndexGenerator(void) const
{
	return mpcSequenceConnection;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateCanAllocate(const char* szClassName)
{
	if (StrEmpty(szClassName))
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate an object of class with empty name.", NULL);
		return false;
	}

	if (!mbInitialised)
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object of class [", szClassName, "].  CObjects has not been initialised.", NULL);
		return false;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateCanAllocate(void)
{
	if (!mbInitialised)
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object.  CObjects has not been initialised.", NULL);
		return false;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An object is found by the name it was given, so one it can't have is
// refused, not changed: a name with a backslash (paths in names have '/'
// on every platform), or of MAX_NAMED_OBJECT_NAME_LENGTH characters or
// more.  An empty name is an unnamed object.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateName(const char* szObjectName)
{
	size	uiLength;

	if (StrEmpty(szObjectName))
	{
		return true;
	}
	uiLength = strlen(szObjectName);
	if (uiLength >= MAX_NAMED_OBJECT_NAME_LENGTH)
	{
		return gcLogger.Error2(__METHOD__, " Cannot allocate an object with a name of [", SizeToString(uiLength), "] characters: the most is [", SizeToString(MAX_NAMED_OBJECT_NAME_LENGTH - 1), "].", NULL);
	}
	if (strchr(szObjectName, '\\') != NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot allocate object [", szObjectName, "]: a name can't have a backslash.  Use '/'.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A transient object may be named, in memory only, but not with a name
// the database holds: it would hide the stored object from Get.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateTransientName(ELifetime eLifetime, const char* szObjectName)
{
	if ((eLifetime != LT_Transient) || StrEmpty(szObjectName) || (mpcDataConnection == NULL))
	{
		return true;
	}
	if (mpcDataConnection->Contains(szObjectName))
	{
		return gcLogger.Error2(__METHOD__, " Cannot allocate transient object [", szObjectName, "]: the database holds an object of that name.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All that is asked before an object of a class known where it is
// compiled is allocated, in one call: AllocateUninitialisedByTemplate is
// compiled for each class, so a call more in it is one more for each (185
// KB of the W65C816's TestStandardLib, when the name's check was made
// there).
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ValidateCanAllocate(ELifetime eLifetime, const char* szObjectName)
{
	return ValidateCanAllocate() && ValidateName(szObjectName) && ValidateTransientName(eLifetime, szObjectName);
}


//////////////////////////////////////////////////////////////////////////
//
// An object of a transient class allocated as persistent: the object is
// transient all the same (PreClass flagged it as Allocate completed its
// class), and the allocator is the mistake.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::ValidateLifetime(CBaseObject* pcObject, ELifetime eLifetime)
{
	CClass*		pcClass;

	if (eLifetime != LT_Persistent)
	{
		return;
	}
	pcClass = pcObject->GetClass();
	if ((pcClass != NULL) && pcClass->IsTransient())
	{
		gcLogger.Error2(__METHOD__, " Object of transient class [", pcObject->ClassName(), "] allocated as persistent.  Allocate it with OT or OL.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::AllocateUninitialisedByClassName(const char* szClassName, const char* szObjectName, OIndex oi)
{
	CBaseObject*	pcObject;
	bool			bResult;

	bResult = ValidateCanAllocate(szClassName) && ValidateName(szObjectName);
	if (!bResult)
	{
		return NULL;
	}

	pcObject = (CBaseObject*)mpcUnknownsAllocatingFrom->Add(szClassName);
	if (pcObject)
	{
		pcObject->Allocate(this);
		pcObject->InitIdentifiers(szObjectName, oi);

	}
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CObjects::StartMemoryIteration(SIndexesIterator* psIter)
{
	OBJECTS_READ();

	CIndexedObjects*	pcIndexedObjects;

	pcIndexedObjects = mcMemory.GetObjects();
	return pcIndexedObjects->StartIteration(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CObjects::IterateMemory(SIndexesIterator* psIter)
{
	OBJECTS_READ();

	CIndexedObjects* pcIndexedObjects;

	pcIndexedObjects = mcMemory.GetObjects();
	return pcIndexedObjects->Iterate(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNamedIndexedObjects* CObjects::GetMemory(void)
{
	return &mcMemory;
}


//////////////////////////////////////////////////////////////////////////
//
// A hollow with its embedded hollows after it.  An empty name is an
// unnamed hollow.
//
//////////////////////////////////////////////////////////////////////////
CHollowObject* CObjects::AllocateHollow(size uiNumEmbedded, const char* szObjectName, OIndex oi)
{
	CHollowObject*	pcHollow;
	void*			pvEmbedded;

	if (uiNumEmbedded == 0)
	{
		return NULL;
	}

	pcHollow = AllocateUninitialisedByTemplate<CHollowObject>(LT_Persistent, szObjectName, oi, sizeof(CHollowEmbeddedObject) * (uiNumEmbedded - 1));
	if (pcHollow == NULL)
	{
		return NULL;
	}
	pcHollow->Init(uiNumEmbedded);

	pvEmbedded = RemapSinglePointer(pcHollow, sizeof(CHollowObject));
	AppendHollowEmbeddedObjects(pcHollow, uiNumEmbedded, pvEmbedded);
	return pcHollow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjects::AppendHollowEmbeddedObjects(CBaseObject* pcHollow, size uiNumEmbedded, void* pvEmbedded)
{
	size					i;
	CHollowEmbeddedObject*	pcEmbeddedObject;

	for (i = 0; i < uiNumEmbedded - 1; i++)
	{
		pcEmbeddedObject = new (pvEmbedded) CHollowEmbeddedObject();
		pcEmbeddedObject->SetEmbedding(pcHollow);
		pvEmbedded = RemapSinglePointer(pvEmbedded, sizeof(CHollowEmbeddedObject));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointers* CObjects::GetStackPointers(void) const
{
	return mpcStackPointers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClasses* CObjects::GetClasses(void)
{
	return &mcClasses;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CConstructors* CObjects::GetConstructors(void) const
{
	return mpcUnknownsAllocatingFrom->GetConstructors();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknowns* CObjects::GetUnknowns(void) const
{
	return mpcUnknownsAllocatingFrom;
}


//////////////////////////////////////////////////////////////////////////
//
// A new object of class szClassName in memory, with the next index.  An
// empty name is an unnamed object; a name must not be taken already.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::AllocateUninitialisedByClassNameAndAddIntoMemory(const char* szClassName, const char* szObjectName)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	OIndex			oi;

	if (!StrEmpty(szObjectName) && Contains(szObjectName))
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object named [", szObjectName, "] class [", szClassName, "].  It already exists.", NULL);
		return NULL;
	}

	oi = GetNextIndex();
	pcObject = AllocateUninitialisedByClassName(szClassName, szObjectName, oi);
	if (pcObject == NULL)
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object named [", szObjectName, "] class [", szClassName, "].", NULL);
		return NULL;
	}

	if (!AddIntoMemory(pcObject))
	{
		mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
		return NULL;
	}
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// A new uninitialised object named szObjectName that takes the place of
// the object with that name (in memory or in the database) if there is
// one: everything pointing to the old one points to the new one.  The
// name is the identity, so the new one keeps the old one's index: the
// database still has the name under it, and what points to it there
// still finds it.  That's so even if the old one can't be read.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::AllocateReplacingNamed(const char* szClassName, const char* szObjectName)
{
	OBJECTS_WRITE();

	CBaseObject*	pvOldObject;
	CBaseObject*	pcObject;
	OIndex			oi;
	bool			bResult;

	pvOldObject = GetFromMemory(szObjectName);
	if (!pvOldObject)
	{
		pvOldObject = GetFromDatabase(szObjectName);
	}
	if (pvOldObject != NULL)
	{
		oi = pvOldObject->GetIndex();
	}
	else
	{
		oi = (mpcDataConnection != NULL) ? mpcDataConnection->GetIndex(szObjectName) : INVALID_O_INDEX;
		if (oi == INVALID_O_INDEX)
		{
			oi = GetNextIndex();
		}
	}

	pcObject = AllocateUninitialisedByClassName(szClassName, szObjectName, oi);
	if (!pcObject)
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object named [", szObjectName, "] class [", szClassName, "].", NULL);
		return NULL;
	}

	if (pvOldObject)
	{
		bResult = ReplaceBaseObject(pvOldObject, pcObject);
		if (!bResult)
		{
			mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
			return NULL;
		}
	}
	else
	{
		bResult = AddIntoMemory(pcObject);
		if (!bResult)
		{
			mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
			return NULL;
		}
	}

	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The object the InternalObjectDeserialiser is about to read: a hollow
// already in memory for it is replaced.  The hollow is found by index, or for a
// named object by name: a hollow made for a name alone (by an external
// read) before the database had the name has an index of its own, and the
// object loaded for it takes the database's.  An empty name is an unnamed
// object; a name taken by an object that isn't hollow fails to go into
// memory.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::AllocateForInternalDeserialisation(const char* szClassName, const char* szObjectName, OIndex oi)
{
	CBaseObject*	pcObject;
	CHollowObject*	pcHollowObject;

	pcObject = GetFromMemory(oi);
	if ((pcObject == NULL) && !StrEmpty(szObjectName))
	{
		pcObject = GetFromMemory(szObjectName);
		if ((pcObject != NULL) && !pcObject->IsHollow())
		{
			pcObject = NULL;
		}
	}

	if (pcObject == NULL)
	{
		pcObject = AllocateUninitialisedByClassName(szClassName, szObjectName, oi);
		if (pcObject == NULL)
		{
			return NULL;
		}
		if (!AddIntoMemory(pcObject))
		{
			mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
			return NULL;
		}
		return pcObject;
	}

	if (!pcObject->IsHollow())
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate object {", ObjectToString(pcObject), "} as class [", szClassName, "].  It already exists in memory (and is not hollow).", NULL);
		return NULL;
	}

	pcHollowObject = (CHollowObject*)pcObject;
	pcObject = AllocateUninitialisedByClassName(szClassName, szObjectName, oi);
	if (pcObject == NULL)
	{
		return NULL;
	}
	if (!ReplaceBaseObject(pcHollowObject, pcObject))
	{
		mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
		return NULL;
	}
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject takes pcExisting's place: what points to pcExisting (or the
// objects embedded in it) points to pcObject instead, pcObject is put in
// memory and pcExisting is freed.  Returns false, with nothing changed,
// when pcObject can't take its place.
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::ReplaceBaseObject(CBaseObject* pcExisting, CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	CObjectRemapFrom	cRemapper;
	size				i;

	if ((pcExisting == NULL) || (pcObject == NULL))
	{
		return false;
	}
	if (pcObject->HasHeapFroms())
	{
		return gcLogger.Error2(__METHOD__, " Cannot remap.  Object has heap froms already.", NULL);
	}

	//pcObject usually has pcExisting's identifiers, so they are taken out of memory before asking whether it can go in.
	//Remap frees pcExisting, so it is the last thing that can't be undone.
	mcMemory.RemoveIdentifiers(pcExisting);
	if (!mcMemory.CanAdd(pcObject))
	{
		mcMemory.Add(pcExisting);
		return false;
	}

	if (pcExisting->IsHollow() && !pcObject->IsHollow() && MustForward())
	{
		//While a load is under way what points to pcExisting does until it ends (LoadBegins).
		cRemapper.RemapFroms(pcExisting, pcObject, !IsLoading());
		Forward((CHollowObject*)pcExisting, pcObject);
	}
	else
	{
		//A hollow being loaded as pcExisting (which couldn't be read) forwards to what replaces that.
		for (i = 0; IsLoading() && (i < masForwarders.NumElements()); i++)
		{
			if (!masForwarders.Get(i)->bPointed && (masForwarders.Get(i)->pcObject == pcExisting))
			{
				masForwarders.Get(i)->pcObject = pcObject;
			}
		}
		cRemapper.Remap(pcExisting, pcObject);
	}
	return AddIntoMemory(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjects::TestRemoveMemoryIdentifiers(CBaseObject* pcObject)
{
	return mcMemory.RemoveIdentifiers(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// A hollow for an object the InternalObjectDeserialiser found a pointer
// to, before reading it.  An empty name is an unnamed hollow.
//
//////////////////////////////////////////////////////////////////////////
CHollowObject* CObjects::AllocateInternalHollow(const char* szObjectName, OIndex oi, size uiNumEmbedded)
{
	OBJECTS_INSIDE();

	CHollowObject*	pcHollow;

	if ((oi == INVALID_O_INDEX) || (oi == NULL_O_INDEX))
	{
		gcLogger.Error2(__METHOD__, " Cannot allocate a hollow object with index [", IndexToString(oi), "].", NULL);
		return NULL;
	}

	pcHollow = AllocateHollow(uiNumEmbedded, szObjectName, oi);
	if (pcHollow == NULL)
	{
		LOG_OBJECT_ALLOCATION_FAILURE("CHollowObject", oi, szObjectName);
		return NULL;
	}

	if (!AddIntoMemory(pcHollow))
	{
		mpcUnknownsAllocatingFrom->RemoveInKill(pcHollow);
		return NULL;
	}
	mHollowAllocationCallback(pcHollow);
	return pcHollow;
}


//////////////////////////////////////////////////////////////////////////
//
// The object named szObjectName in memory, or a hollow for it to be loaded
// later.  The hollow has the database's index for the name, which the
// object loaded for it keeps (so it keeps its place in a set), or else the
// next index.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CObjects::GetNamedOrAllocateHollow(const char* szObjectName, size uiNumEmbedded)
{
	OBJECTS_INSIDE();

	CHollowObject*	pcHollow;
	bool			bResult;
	CBaseObject*	pvExisting;
	OIndex			oi;

	if (StrEmpty(szObjectName))
	{
		return NULL;
	}

	pvExisting = GetFromMemory(szObjectName);
	if (pvExisting)
	{
		return pvExisting;
	}

	oi = (mpcDataConnection != NULL) ? mpcDataConnection->GetIndex(szObjectName) : INVALID_O_INDEX;
	if (oi == INVALID_O_INDEX)
	{
		oi = GetNextIndex();
	}
	pcHollow = AllocateHollow(uiNumEmbedded, szObjectName, oi);
	if (!pcHollow)
	{
		return NULL;
	}

	bResult = AddIntoMemory(pcHollow);
	if (!bResult)
	{
		mpcUnknownsAllocatingFrom->RemoveInKill(pcHollow);
		return NULL;
	}

	return pcHollow;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees pcObject from memory but not from the database (Kill of a stored
// object, or one that couldn't be read): what points to it (or its
// embedded objects) points to a hollow with its index and name instead,
// so using it reads it again.  If nothing points to it the hollow is
// freed too.
//
//////////////////////////////////////////////////////////////////////////
void CObjects::ReplaceWithHollow(CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	CHollowObject*	pcHollow;

	pcHollow = AllocateHollow(pcObject->NumEmbedded(), pcObject->GetName(), pcObject->GetIndex());
	if ((pcHollow != NULL) && !ReplaceBaseObject(pcObject, pcHollow))
	{
		mpcUnknownsAllocatingFrom->RemoveInKill(pcHollow);
		pcHollow = NULL;
	}

	if (pcHollow == NULL)
	{
		//Nothing stands in for it, so it is freed as an object not in the database is.  Not by Kill: this is reached from
		//Kill, which has already marked it killed.
		LoadedGoes(pcObject);
		pcObject->KillInternal(pcObject->HasHeapFroms(), true);
		return;
	}

	//Both ask about the hollow and the hollows embedded in it.
	if (!pcHollow->HasHeapFroms() && !pcHollow->HasStackFroms())
	{
		LoadedGoes(pcHollow);
		pcHollow->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsInit(void)
{
	ObjectsInit(NULL, &gcTransientSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// The global objects, allocating from the global unknowns.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsInit(CDataConnection* pcDataConnection, CSequenceConnection* pcSequenceConnection)
{
	ObjectsInit(&gcUnknowns, pcDataConnection, pcSequenceConnection);
}


//////////////////////////////////////////////////////////////////////////
//
// The global objects, allocating from pcUnknowns.  The global unknowns are
// Init'd either way: ObjectsKill Kills them.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsInit(CUnknowns* pcUnknowns, CDataConnection* pcDataConnection, CSequenceConnection* pcSequenceConnection)
{
	if (gbObjects)
	{
		gcLogger.Error2(__METHOD__, " Objects has already been initialised.", NULL);
	}

	UnknownsInit();
	TransientSequenceInit();
	gcStackPointers.Init();
	gcObjects.Init(pcUnknowns, &gcStackPointers, pcDataConnection, pcSequenceConnection);
	gbObjects = true;
	ObjectsHomeThread(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsKill(bool bValidate)
{
	if (ObjectsNumThreads() > 0)
	{
		//Their objects would be freed under them.
		gcLogger.Error2(__METHOD__, " Objects cannot be killed while [", SizeToString(ObjectsNumThreads()), "] other threads are registered (ObjectsThreadKill).", NULL);
		return;
	}

	if (bValidate)
	{
		if (!gbObjects)
		{
			gcLogger.Error2(__METHOD__, " Objects has already been Killed.", NULL);
		}

		if (gcStackPointers.NumElements() > 0)
		{
			gcObjects.DumpStackPointers();
			gcLogger.Error2(__METHOD__, " Found unfreed stack pointers.", NULL);
		}
	}

	gcObjects.Kill();
	gcStackPointers.Kill();
	TransientSequenceKill();
	UnknownsKill();

	if (IsObjectsLocking())
	{
		ObjectsLocking(false);
	}
	gbObjects = false;
	ObjectsHomeThread(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsValidate(void)
{
	if (!gbObjects)
	{
		return gcLogger.Error2(__METHOD__, " Objects have not been initialised.  Call ObjectsInit().", NULL);
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsCollect(void)
{
	if (ObjectsValidate())
	{
		gcObjects.Collect();
		gcObjects.FreeForwarders();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsDiscard(void)
{
	if (!ObjectsValidate())
	{
		return;
	}

	gcObjects.Discard();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsFlush(void)
{
	if (!ObjectsValidate())
	{
		return false;
	}

	return gcObjects.Flush();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsDump(void)
{
	if (!ObjectsValidate())
	{
		return;
	}

	gcObjects.DumpMemoryUseIteration();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRoot> ORoot(void)
{
	return ObjectsCurrent()->Root();
}

