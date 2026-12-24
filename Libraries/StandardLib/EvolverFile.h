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
#ifndef __EVOLVER_FILE_H__
#define __EVOLVER_FILE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/DataConnection.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/SequenceConnection.h"
#include "ObjectSchema.h"


class CSerialisedObject;


//A record of the file, as a store would hold it.
struct SEvolverFileRecord
{
	OIndex	oi;
	CChars	szName;  //Empty for an unnamed object.
	void*	pvData;
	lsize	uiSize;
};


typedef CArrayTemplate<SEvolverFileRecord>	CArrayEvolverFileRecord;


//Design page: Docs/libraries/standardlib/evolver.md
//A chunk file of objects made into a store for the evolver to evolve: the object system of the file's evolver program
//is made over it, as its data connection and its sequence.  Each record is read once, and held as a store's record
//would be: its class by the file's schema's number, with a froms part that lists no holder (a file's records list
//none).  What the run writes is kept, nothing is written to the file, and Write puts the evolved file in its place.
class CEvolverFile : public CDataConnection, public CSequenceConnection
{
protected:
	CChars						mszDirectory;
	CChars						mszName;  //The file's name without its extension.
	CObjectSchema				mcSchema;  //The file's, as it was written.
	CArrayEvolverFileRecord		masRecords;  //Sorted by index.
	CHashMapString<OIndex>		mcNames;
	OIndex						moiNext;

public:
	//noinspection UnusedLibraryFunction: library API: a schema's evolver program for its files calls it; TestStandardLib and those programs aren't in the analysed solutions.
	bool			Init(const char* szFilename);
	void			Kill(void) override;
	bool			Write(CObjectSchema* pcSchema);

	bool			Add(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool			Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool			Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;
	bool			Set(OIndex oi, void* pvData) override;
	bool			Set(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool			Set(const char* szName, void* pvData) override;
	bool			Set(const char* szName, void* pvData, lsize uiDataSize) override;
	bool			Set(CChars* pszName, void* pvData) override;
	bool			Set(CChars* pszName, void* pvData, lsize uiDataSize) override;
	bool			Put(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool			Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool			Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;
	bool			Remove(OIndex oi) override;
	bool			Remove(const char* szName) override;
	bool			Remove(CChars* pszName) override;
	bool			Flush(void) override;
	bool			Flush(bool bClearCache) override;
	bool			IsWriteThrough(void) override;
	bool			CommitSoFar(void) override;
	lsize			UncommittedBytes(void) override;

	bool			Get(OIndex oi, void* pvData) override;
	bool			Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool			Get(const char* szName, void* pvData) override;
	bool			Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool			Get(CChars* pszName, void* pvData) override;
	bool			Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool			GetName(OIndex oi, CChars* pszName) override;
	bool			GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength) override;
	OIndex			GetIndex(const char* szName) override;
	OIndex			GetIndex(CChars* pszName) override;
	bool			Contains(OIndex oi) override;
	bool			Contains(const char* szName) override;
	bool			Contains(CChars* pszName) override;
	OIndex			StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	OIndex			IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	bool			StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;
	bool			NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;

	OIndex			GetNext(void) override;
	OIndex			PeekNext(void) override;

protected:
	bool					ReadRecords(void);
	bool					ReadRecord(CSerialisedObject* pcSerialised);
	bool					CountObjects(const char* szClassName, size* puiCount, size uiDepth);
	bool					MakeSchemaRecord(void);
	bool					Store(OIndex oi, const char* szName, void* pvData, lsize uiDataSize, bool bMayAdd, bool bMayReplace);
	SEvolverFileRecord*		Find(OIndex oi);
	size					FindPosition(OIndex oi, bool* pbFound);
	bool					CopyOut(SEvolverFileRecord* psRecord, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);
	OIndex					IterateFrom(SIndexTreeFileIterator* psIterator, size uiPosition, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	bool					IterateNameFrom(SIndexTreeFileIterator* psIterator, size uiPosition, char* szKey, OIndex* poi);
	bool					ToFileRecord(SEvolverFileRecord* psRecord, CObjectSchema* pcSchema, CMemoryFile* pcFile);
	void					FileName(const char* szName, CChars* pszFilename);
};


#endif // __EVOLVER_FILE_H__
