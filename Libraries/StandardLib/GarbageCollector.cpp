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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MD5.h"
#include "BaseLib/SystemAllocator.h"
#include "ObjectHeader.h"
#include "Objects.h"
#include "ObjectsLock.h"
#include "ObjectSchema.h"
#include "GarbageCollector.h"


#define GARBAGE_READS_LOCKED	1024	//Objects read before their locks are let go of.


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
	miRemoved = 0;
	muiBatchSize = GARBAGE_BATCH_SIZE;
	muiInBatch = 0;
	memset(&msRun, 0, sizeof(SGarbageRun));
	mszMarksFile.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageCollector::Kill(void)
{
	mszMarksFile.Kill();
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
void CGarbageCollector::SetBatchSize(lsize uiBatchSize)
{
	muiBatchSize = uiBatchSize;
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
	return ReadReached();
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

	//Not an iteration through the session, which would list the indices and lock every record.
	sIter.Init();
	oi = mpcConnection->NextStoredIndex(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		if ((oi >= FIRST_O_INDEX) && (oi < FIRST_RESERVED_O_INDEX))
		{
			if (!mcMarks.Set(oi, GM_Unreached))
			{
				sIter.Kill();
				return Refuse(__METHOD__, "there isn't enough memory for its marks");
			}
			miRecords++;
		}
		oi = mpcConnection->NextStoredIndex(&sIter);
	}
	if (sIter.bPassedOver)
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
		if ((miRead % GARBAGE_READS_LOCKED) == 0)
		{
			ReturnOnFalse(LetGoOfLocks());
		}
	}
	return LetGoOfLocks();
}


//////////////////////////////////////////////////////////////////////////
//
// A session keeps a lock for each record it has read until it commits.  With
// nothing changed that writes nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::LetGoOfLocks(void)
{
	if (mpcConnection->UncommittedBytes() != 0)
	{
		return Refuse(__METHOD__, "a class saves objects as it is loaded");
	}
	if (!mpcConnection->CommitSoFar())
	{
		return Refuse(__METHOD__, "it isn't open, or a commit failed");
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
// Deletes the store's garbage, or goes on deleting what a Collect that was
// stopped had found: garbage made since then waits for the next.  The marks
// of what is still to be deleted are kept in a file in szDirectory, the
// store's own.  False, with the reason logged, if it is stopped, and what is
// deleted by then stays so.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Collect(const char* szDirectory)
{
	CFileUtil	cFileUtil;

	mszMarksFile.Set(szDirectory);
	cFileUtil.AppendToPath(&mszMarksFile, GARBAGE_MARKS_FILE);
	miRemoved = 0;
	muiInBatch = 0;

	ReturnOnFalse(CheckStore());
	if (!FindRun())
	{
		ReturnOnFalse(Mark());
		ReturnOnFalse(RemoveNamed());
		ReturnOnFalse(StartRun());
	}
	return Sweep();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the store has a run to go on with, whose marks file is whole.  One
// of an older major version isn't: an evolver's rules see every object, and
// may have given garbage a holder.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::FindRun(void)
{
	SGarbagePage*	psPage;
	uint8			auiMD5[sizeof(msRun.auiMD5)];
	lsize			uiSize;
	bool			bResult;

	if (!mpcConnection->Contains(GARBAGE_RUN_O_INDEX))
	{
		return false;
	}
	uiSize = 0;
	if (!mpcConnection->Get(GARBAGE_RUN_O_INDEX, &uiSize, &msRun, sizeof(SGarbageRun)) || (uiSize != sizeof(SGarbageRun)))
	{
		return false;
	}
	if ((msRun.uiFormat != GARBAGE_RUN) || (msRun.uiMajorVersion != mpcObjects->muiMajorVersion))
	{
		return false;
	}

	psPage = (SGarbagePage*)mpcMalloc->Malloc(sizeof(SGarbagePage));
	if (psPage == NULL)
	{
		return false;
	}
	bResult = HashMarks(psPage, auiMD5) && (memcmp(auiMD5, msRun.auiMD5, sizeof(auiMD5)) == 0);
	mpcMalloc->Free(psPage);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The MD5 of the marks file.  False if there isn't one that can be read.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::HashMarks(SGarbagePage* psPage, uint8* puiMD5)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;
	SMD5Context	sMD5;
	bool		bResult;

	if (!cFileUtil.Exists(mszMarksFile.Text()))
	{
		return false;
	}
	cFile.Init(mszMarksFile.Text());
	bResult = cFile.Open(EFM_Read);
	if (bResult)
	{
		MD5Init(&sMD5);
		while (cFile.Read(psPage, sizeof(SGarbagePage), 1) == 1)
		{
			MD5Update(&sMD5, (uint8*)psPage, sizeof(SGarbagePage));
		}
		bResult = (cFile.Tell() == cFile.Size());
		MD5Final(&sMD5);
		memcpy(puiMD5, sMD5.digest, sizeof(msRun.auiMD5));
		cFile.Close();
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The garbage with names goes first, and isn't in the marks file: a program
// can load an object by its name though nothing holds it, and give it a
// holder.  What it holds would live again with it.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::RemoveNamed(void)
{
	CArrayOIndex	aoiNamed;
	lsize			i;
	bool			bResult;

	aoiNamed.Init();
	bResult = FindNamed(&aoiNamed);
	for (i = 0; bResult && (i < aoiNamed.NumElements()); i++)
	{
		mcMarks.Set(aoiNamed.GetValue(i), GM_NoRecord);
		bResult = Remove(aoiNamed.GetValue(i));
		if (bResult && (muiInBatch >= muiBatchSize))
		{
			bResult = CommitBatch();
		}
	}
	aoiNamed.Kill();
	return bResult && CommitBatch();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::FindNamed(CArrayOIndex* paoiNamed)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	bool					bExists;

	bExists = mpcConnection->StartNameIteration(&sIter, NULL, &oi);
	while (bExists)
	{
		if (IsGarbage(oi))
		{
			paoiNamed->Add(oi);
		}
		bExists = mpcConnection->NameIterate(&sIter, NULL, &oi);
	}
	sIter.Kill();
	if (mpcConnection->HasIterationFailed())
	{
		return Refuse(__METHOD__, "its names can't all be listed");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the marks file, and then the store's record of the run: from there
// on a run that is stopped is gone on with.  The marks' memory is freed.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::StartRun(void)
{
	SGarbagePage*	psPage;
	bool			bResult;

	psPage = (SGarbagePage*)mpcMalloc->Malloc(sizeof(SGarbagePage));
	if (psPage == NULL)
	{
		return Refuse(__METHOD__, "there isn't enough memory for a page of its marks");
	}
	memset(&msRun, 0, sizeof(SGarbageRun));
	msRun.uiFormat = GARBAGE_RUN;
	msRun.uiMajorVersion = mpcObjects->muiMajorVersion;
	bResult = WriteMarks(psPage);
	mpcMalloc->Free(psPage);
	if (!bResult)
	{
		return Refuse(__METHOD__, "its marks file can't be written");
	}

	mcMarks.Kill();
	mcMarks.Init(mpcMalloc);
	maoiWork.ReInit();
	return PutRun() && CommitBatch();
}


//////////////////////////////////////////////////////////////////////////
//
// The pages that have garbage in them, in the order the marks are walked.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::WriteMarks(SGarbagePage* psPage)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;
	SMD5Context	sMD5;
	size		i;
	size		uiMark;
	bool		bResult;

	cFile.Init(mszMarksFile.Text());
	bResult = cFile.Open(EFM_Write_Create);
	if (bResult)
	{
		MD5Init(&sMD5);
		for (i = 0; bResult && (i < mcMarks.NumPages()); i++)
		{
			mcMarks.CopyPage(i, psPage);
			uiMark = 0;
			if (psPage->FindNext(&uiMark, GM_Unreached))
			{
				MD5Update(&sMD5, (uint8*)psPage, sizeof(SGarbagePage));
				bResult = (cFile.Write(psPage, sizeof(SGarbagePage), 1) == 1);
			}
		}
		MD5Final(&sMD5);
		memcpy(msRun.auiMD5, sMD5.digest, sizeof(msRun.auiMD5));
		bResult &= cFile.Close();
	}
	cFile.Kill();

	//The store's record of the run mustn't reach the disk before the file does.
	return bResult && cFileUtil.SyncFile(mszMarksFile.Text()) && cFileUtil.SyncParentDirectory(mszMarksFile.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes what is left of the marks file's garbage, then the store's record
// of the run, and then the file, which means nothing without the record.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Sweep(void)
{
	CFileUtil		cFileUtil;
	CDiskFile		cFile;
	SGarbagePage*	psPage;
	bool			bResult;

	psPage = (SGarbagePage*)mpcMalloc->Malloc(sizeof(SGarbagePage));
	if (psPage == NULL)
	{
		return Refuse(__METHOD__, "there isn't enough memory for a page of its marks");
	}
	cFile.Init(mszMarksFile.Text());
	bResult = cFile.Open(EFM_Read);
	if (bResult)
	{
		bResult = SweepMarks(&cFile, psPage);
		cFile.Close();
	}
	else
	{
		Refuse(__METHOD__, "its marks file can't be opened");
	}
	cFile.Kill();
	mpcMalloc->Free(psPage);

	bResult = bResult && mpcConnection->Remove(GARBAGE_RUN_O_INDEX) && CommitBatch();
	if (bResult)
	{
		cFileUtil.Delete(mszMarksFile.Text());
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::SweepMarks(CDiskFile* pcFile, SGarbagePage* psPage)
{
	int64	iPages;

	iPages = (int64)(pcFile->Size() / sizeof(SGarbagePage));
	if (!pcFile->Seek((filePos)(msRun.iPage * sizeof(SGarbagePage)), EFSO_SET))
	{
		return Refuse(__METHOD__, "its marks file can't be read");
	}
	while (msRun.iPage < iPages)
	{
		if (pcFile->Read(psPage, sizeof(SGarbagePage), 1) != 1)
		{
			return Refuse(__METHOD__, "its marks file can't be read");
		}
		ReturnOnFalse(SweepPage(psPage));
		msRun.iPage++;
		msRun.iMark = 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::SweepPage(SGarbagePage* psPage)
{
	size	uiMark;

	uiMark = (size)msRun.iMark;
	while (psPage->FindNext(&uiMark, GM_Unreached))
	{
		ReturnOnFalse(Remove(psPage->iPage * GARBAGE_PAGE_MARKS + (OIndex)(uiMark - 1)));
		msRun.iMark = (int64)uiMark;
		if (muiInBatch >= muiBatchSize)
		{
			ReturnOnFalse(PutRun() && CommitBatch());
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A program that used the store since it was marked may have destroyed oi.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::Remove(OIndex oi)
{
	if (!mpcConnection->HasRecord(oi))
	{
		return true;
	}
	if (!mpcConnection->Remove(oi))
	{
		return Refuse(__METHOD__, "an object can't be removed");
	}
	miRemoved++;
	muiInBatch++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::PutRun(void)
{
	if (!mpcConnection->Put(GARBAGE_RUN_O_INDEX, GARBAGE_RUN_OBJECT_NAME, &msRun, sizeof(SGarbageRun)))
	{
		return Refuse(__METHOD__, "how far it is can't be written");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageCollector::CommitBatch(void)
{
	muiInBatch = 0;
	if (!mpcObjects->CommitSoFar())
	{
		return Refuse(__METHOD__, "a commit failed");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CGarbageCollector::NumRemoved(void)
{
	return miRemoved;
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

