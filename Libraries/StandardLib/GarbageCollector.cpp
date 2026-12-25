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
#include "BaseLib/Logger.h"
#include "BaseLib/SystemAllocator.h"
#include "ObjectFileGeneral.h"
#include "ObjectHeader.h"
#include "Objects.h"
#include "ObjectsLock.h"
#include "ObjectSchema.h"
#include "GarbageCollector.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageDeserialiser::Init(CObjects* pcObjects, CDataConnection* pcDataConnection, CNamedIndexedObjects* pcMemory, CGarbageCollector* pcCollector)
{
	CInternalObjectDeserialiser::Init(pcObjects, pcDataConnection, pcMemory);
	mpcCollector = pcCollector;
}


//////////////////////////////////////////////////////////////////////////
//
// Asked of each object pointed at that isn't in memory: all of them but the
// object being loaded, which is reached, and one it points at twice.  A
// named object is found by its name, as its hollow would load it: the name
// may have been given to another object since the pointer was saved.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageDeserialiser::IsMissing(CObjectIdentifier* pcIdentifier)
{
	OIndex	oi;

	oi = INVALID_O_INDEX;
	if (pcIdentifier->IsNamed())
	{
		oi = mpcDataConnection->GetIndex(pcIdentifier->GetName());
	}
	if (oi == INVALID_O_INDEX)
	{
		oi = pcIdentifier->moi;
	}
	if (mpcCollector->Reach(oi))
	{
		return false;
	}
	return !pcIdentifier->IsNamed() || !mpcObjects->SourcesContain(pcIdentifier->GetName());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageCollector::Init(CObjects* pcObjects)
{
	Init(pcObjects, &gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//
// pcMalloc gives the marks' memory, which grows with the store.
//
//////////////////////////////////////////////////////////////////////////
void CGarbageCollector::Init(CObjects* pcObjects, CMallocator* pcMalloc)
{
	mpcObjects = pcObjects;
	mpcConnection = pcObjects->mpcDataConnection;
	mpcMalloc = pcMalloc;
	mcMarks.Init(pcMalloc);
	mcDeserialiser.Init(pcObjects, mpcConnection, &pcObjects->mcMemory, this);
	maoiWork.Init();
	muiWorkListSize = GARBAGE_WORK_LIST_SIZE;
	msWorkIter.Init();
	miRecords = 0;
	miReached = 0;
	miRead = 0;
	miMissing = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageCollector::Kill(void)
{
	maoiWork.Kill();
	mcDeserialiser.Kill();
	mcMarks.Kill();
	mpcConnection = NULL;
	mpcObjects = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageCollector::SetWorkListSize(lsize uiWorkListSize)
{
	muiWorkListSize = uiWorkListSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Refuse(const char* szMethod, const char* szWhy)
{
	return gcLogger.Error2(szMethod, " The store's garbage can't be collected: ", szWhy, ".", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What can be known before anything is read.  A stack's garbage isn't
// known from one layer of it: an object of the world may be held only by
// one of the level's.  A layer that has removed objects of those below it
// holds their tombstones, so it is known when it is opened alone.  One that
// hasn't can't be told from a store: its pointers to objects of the layers
// below are missing ones (NumMissing).
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::CheckStore(void)
{
	if (mpcConnection == NULL)
	{
		return Refuse(__METHOD__, "the objects have no database");
	}
	if (IsObjectsLocking())
	{
		return Refuse(__METHOD__, "other threads use the objects");
	}
	if (mpcConnection->NumLayers() > 1)
	{
		return Refuse(__METHOD__, "it is a stack of layers");
	}
	if (mpcConnection->Contains(TOMBSTONES_MARKER_O_INDEX))
	{
		return Refuse(__METHOD__, "it is a layer of a stack, opened without the layers below it");
	}
	if (!mpcObjects->CheckSchema())
	{
		return Refuse(__METHOD__, "its schema isn't this program's");
	}
	if (mpcObjects->NumMemoryIndexes() != 0)
	{
		return Refuse(__METHOD__, "there are objects in memory");
	}
	if (mpcConnection->UncommittedBytes() != 0)
	{
		return Refuse(__METHOD__, "it has changes that aren't committed");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks each object that can't be reached from the root as garbage.
// Nothing is written.  False, with the reason logged, if the store can't be
// collected or an object in it can't be read.
// 
// All the memory the marks need is taken by listing the records, before any
// object is read.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Mark(void)
{
	OIndex	oiRoot;

	mcMarks.Kill();
	mcMarks.Init(mpcMalloc);
	maoiWork.ReInit();
	msWorkIter.Init();
	miRecords = 0;
	miReached = 0;
	miRead = 0;
	miMissing = 0;

	ReturnOnFalse(CheckStore());
	oiRoot = mpcConnection->GetIndex(ROOT_NAME);
	if (oiRoot == INVALID_O_INDEX)
	{
		return Refuse(__METHOD__, "it has no root");
	}
	ReturnOnFalse(ListRecords());
	if (!Reach(oiRoot))
	{
		return Refuse(__METHOD__, "its root has no record");
	}
	ReturnOnFalse(ReadReached());

	if (mpcConnection->UncommittedBytes() != 0)
	{
		return Refuse(__METHOD__, "a class saves objects as it is loaded");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks every object's record as unreached.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::ListRecords(void)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;

	oi = mpcConnection->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		if ((oi >= FIRST_O_INDEX) && (oi < FIRST_RESERVED_O_INDEX))
		{
			if (!mcMarks.Set(oi, GM_Unreached))
			{
				return Refuse(__METHOD__, "there isn't enough memory for its marks");
			}
			miRecords++;
		}
		oi = mpcConnection->IndexIterate(&sIter, NULL, NULL, 0);
	}
	if (mpcConnection->HasIterationFailed())
	{
		return Refuse(__METHOD__, "its records can't all be listed");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// oi is held by something alive.  False if the store has no record of it: it
// was destroyed while the holder was out of memory.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Reach(OIndex oi)
{
	EGarbageMark	eMark;

	eMark = ((oi >= FIRST_O_INDEX) && (oi < FIRST_RESERVED_O_INDEX)) ? mcMarks.Get(oi) : GM_NoRecord;
	if (eMark == GM_NoRecord)
	{
		miMissing++;
		return false;
	}
	if (eMark == GM_Unreached)
	{
		mcMarks.Set(oi, GM_Reached);
		miReached++;
		if (maoiWork.NumElements() < muiWorkListSize)
		{
			maoiWork.Add(oi);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads every reached object, and so reaches those they point at, until none is left.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::ReadReached(void)
{
	OIndex	oi;

	while (miReached > 0)
	{
		oi = GetNextReached();
		mcMarks.Set(oi, GM_Read);
		miReached--;
		miRead++;
		if (!ReadObject(oi))
		{
			return Refuse(__METHOD__, "an object in it can't be read");
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Called while some object is marked GM_Reached.  When the work list is
// empty none of them is on it, and it is filled from the marks, going on
// from where the last fill stopped and round to the start.
//
//////////////////////////////////////////////////////////////////////////
OIndex CGarbageCollector::GetNextReached(void)
{
	OIndex	oi;
	OIndex	oiOther;

	if (maoiWork.NumElements() > 0)
	{
		return maoiWork.Pop();
	}

	oi = mcMarks.FindNext(&msWorkIter, GM_Reached);
	if (oi == INVALID_O_INDEX)
	{
		msWorkIter.Init();
		oi = mcMarks.FindNext(&msWorkIter, GM_Reached);
	}
	oiOther = oi;
	while ((oiOther != INVALID_O_INDEX) && (maoiWork.NumElements() < muiWorkListSize))
	{
		oiOther = mcMarks.FindNext(&msWorkIter, GM_Reached);
		if (oiOther != INVALID_O_INDEX)
		{
			maoiWork.Add(oiOther);
		}
	}
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
// Loads the object, which reaches what it points at, and frees it with the
// hollows made for that, as unloading all objects does.  Nothing is saved,
// also if the object's class changed it as it was loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::ReadObject(OIndex oi)
{
	CBaseObject*	pcObject;
	bool			bResult;

	pcObject = mcDeserialiser.Read(oi);
	bResult = (pcObject != NULL) && (pcObject->GetIndex() == oi);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " The record of index [", IndexToString(oi), "] doesn't hold an object of that index that can be read.", NULL);
	}
	mpcObjects->FreeAllInKillOrder(true);
	mpcObjects->mcMemory.ReInit();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Once Mark has returned true.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::IsGarbage(OIndex oi)
{
	return (oi >= FIRST_O_INDEX) && (mcMarks.Get(oi) == GM_Unreached);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CGarbageCollector::NumLive(void)
{
	return miRead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CGarbageCollector::NumGarbage(void)
{
	return miRecords - miRead;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CGarbageCollector::NumMissing(void)
{
	return miMissing;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CGarbageCollector::NumMarkBytes(void)
{
	return mcMarks.NumBytes();
}

