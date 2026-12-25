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
#ifndef __GARBAGE_COLLECTOR_H__
#define __GARBAGE_COLLECTOR_H__
#include "BaseLib/Chars.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/IndexedGeneral.h"
#include "InternalObjectDeserialiser.h"
#include "ObjectFileGeneral.h"
#include "GarbageMarks.h"


class CObjects;
class CGarbageCollector;


//Reached objects not yet read that are kept in a list, 8 bytes each.  The rest are found again from their marks.
#ifdef __LIBC65__
#define GARBAGE_WORK_LIST_SIZE	1024
#else
#define GARBAGE_WORK_LIST_SIZE	((lsize)1024 * 1024)
#endif // __LIBC65__

//Garbage objects deleted in one commit.  Fewer pay for more commits, and what a commit of many takes grows faster than
//their number (CLogFile::FindTouchingWriteCommands looks through all the writes that wait).
#ifdef __LIBC65__
#define GARBAGE_BATCH_SIZE		1000
#else
#define GARBAGE_BATCH_SIZE		10000
#endif // __LIBC65__

//The marks of the garbage being deleted, in the directory Collect is given.
#define GARBAGE_MARKS_FILE		"Garbage.marks"

//What the record of a run starts with, and the version of it and of the marks file.
#define GARBAGE_RUN				OBJECT_FILE_MAGIC('G', 'B', '1')


//The store's record of a run that has begun to delete the garbage in its marks file (GARBAGE_RUN_O_INDEX).  It is put
//in the commit that deletes each batch, so it never disagrees with what is deleted.
struct SGarbageRun
{
	uint32	uiFormat;
	uint32	uiMajorVersion;  //Of the store when it was marked.
	uint8	auiMD5[16];  //The marks file's.
	int64	iPage;  //Where in the file the deleting is.
	int64	iMark;
};


//Loads an object as any load does, with hollows for what it points at, and tells its collector of each pointer as the
//load asks whether what it points at is missing.  The collector's marks know, so the store isn't asked.
class CGarbageDeserialiser : public CInternalObjectDeserialiser
{
protected:
	CGarbageCollector*	mpcCollector;

public:
	void	Init(CObjects* pcObjects, CDataConnection* pcDataConnection, CNamedIndexedObjects* pcMemory, CGarbageCollector* pcCollector);

	bool	IsMissing(CObjectIdentifier* pcIdentifier) override;
};


//Deletes the objects of a Codabase that nothing reaches from its root.  A program that has the classes in the store
//makes one over the store's object system, before any object is loaded or made.  No other program, and no other thread
//of this one, uses the store meanwhile.
//
//A Collect that was stopped while it deleted leaves a store that programs can use, and the next one goes on with it.
//Garbage has no name by then, new objects have new indexes, and a deleted index is never given out again, so nothing
//can come to hold what is left of it.
class CGarbageCollector
{
friend class CGarbageDeserialiser;
protected:
	CObjects*				mpcObjects;
	CDataConnection*		mpcConnection;
	CMallocator*			mpcMalloc;
	CGarbageMarks			mcMarks;
	CGarbageDeserialiser	mcDeserialiser;
	CArrayOIndex			maoiWork;  //Objects marked GM_Reached.  When it is empty no others are listed, so it is filled from the marks.
	lsize					muiWorkListSize;
	SGarbageMarkIterator	msWorkIter;  //Where filling the work list from the marks got to.
	int64					miRecords;
	int64					miReached;  //Marked GM_Reached, on the work list or not.
	int64					miRead;
	int64					miMissing;
	int64					miRemoved;
	lsize					muiBatchSize;
	lsize					muiInBatch;  //Removed since the last commit.
	SGarbageRun				msRun;
	CChars					mszMarksFile;
	SGarbagePage*			mpsPage;  //The page of the marks file being written or read, while Collect runs.

public:
	void	Init(CObjects* pcObjects);
	void	Init(CObjects* pcObjects, CMallocator* pcMalloc);
	void	Kill(void);

	void	SetWorkListSize(lsize uiWorkListSize);
	void	SetBatchSize(lsize uiBatchSize);

	bool	Collect(const char* szDirectory);
	int64	NumRemoved(void);

	//Mark alone says what is garbage, and deletes nothing.  The rest is what the last Mark, or a Collect that marked, found.
	bool	Mark(void);
	bool	IsGarbage(OIndex oi);  //After Mark, not Collect.
	int64	NumLive(void);
	int64	NumGarbage(void);
	int64	NumMissing(void);  //Pointers in live objects to an index the store has no record of: to a destroyed object.
	lsize	NumMarkBytes(void);

protected:
	bool	Refuse(const char* szMethod, const char* szWhy);
	bool	CheckStore(void);
	bool	ListRecords(void);
	bool	ReadReached(void);
	OIndex	GetNextReached(void);
	bool	ReadObject(OIndex oi);
	bool	Reach(OIndex oi);
	bool	LetGoOfLocks(void);

	bool	CollectGarbage(void);
	bool	FindRun(void);
	bool	RemoveNamed(void);
	bool	FindNamed(CArrayOIndex* paoiNamed);
	bool	StartRun(void);
	bool	WriteMarks(void);
	bool	HashMarks(uint8* puiMD5);
	bool	Sweep(void);
	bool	SweepMarks(CDiskFile* pcFile);
	bool	SweepPage(void);
	bool	Remove(OIndex oi);
	bool	PutRun(void);
	bool	CommitBatch(void);
};


#endif // __GARBAGE_COLLECTOR_H__

