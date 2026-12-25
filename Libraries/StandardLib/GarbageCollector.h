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
#include "BaseLib/IndexedGeneral.h"
#include "InternalObjectDeserialiser.h"
#include "GarbageMarks.h"


class CObjects;
class CGarbageCollector;


//Reached objects not yet read that are kept in a list, 8 bytes each.  The rest are found again from their marks.
#ifdef __LIBC65__
#define GARBAGE_WORK_LIST_SIZE	1024
#else
#define GARBAGE_WORK_LIST_SIZE	((lsize)1024 * 1024)
#endif // __LIBC65__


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


//Finds the objects of a Codabase that nothing reaches from its root.  A program that has the classes in the store makes
//one over the store's object system, before any object is loaded or made.  No other program, and no other thread of this
//one, uses the store meanwhile.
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

public:
	void	Init(CObjects* pcObjects);
	void	Init(CObjects* pcObjects, CMallocator* pcMalloc);
	void	Kill(void);

	void	SetWorkListSize(lsize uiWorkListSize);

	bool	Mark(void);
	bool	IsGarbage(OIndex oi);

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
};


#endif // __GARBAGE_COLLECTOR_H__

