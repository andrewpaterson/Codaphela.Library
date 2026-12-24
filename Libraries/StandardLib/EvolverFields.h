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
#ifndef __EVOLVER_FIELDS_H__
#define __EVOLVER_FIELDS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MemoryFile.h"
#include "ObjectDescriptions.h"
#include "ObjectHeader.h"
#include "ObjectReader.h"
#include "PointerObject.h"
#include "UnmanagedField.h"


class CEvolver;
class CEvolverFields;
class CObjectSchema;


//What a field of an old record is: which of a class's lists it was declared in.
enum EEvolverFieldKind
{
	EFK_Embedded,
	EFK_Pointer,
	EFK_Primitive,
	EFK_Unmanaged,
};


//One field of an old record: its description in the old schema and where its bytes are in the record.
struct SEvolverField
{
	SObjectFieldDescription*	psDescription;
	EEvolverFieldKind			eKind;
	filePos						iStart;
	filePos						iEnd;
	CEvolverFields*				pcEmbedded;  //An embedded object's fields, NULL for the rest.
	bool						bTaken;  //Copied across by the evolver: no longer in the map.
};


//A holder an old record lists (CBaseObject::SaveHeapFroms), and which of its embedded objects, counted as the holders
//are written (each embedded object's before its container's), it holds.
struct SEvolverHolder
{
	size		uiPosition;
	int32		iType;
	OIndex		oi;
	CChars		szName;
	uint16		uiNumEmbedded;
	uint16		uiEmbeddedIndex;
};


typedef CArrayTemplate<SEvolverField>	CArrayEvolverField;
typedef CArrayTemplate<SEvolverHolder>	CArrayEvolverHolder;


//Design page: Docs/libraries/standardlib/evolver.md
//The old fields of one object, as its record was written by the schema the store had before the evolution: the map a
//FieldChange rule is given.  A field is found by its name, and by its declaring class where a base and a derived class
//both declare one of that name.  Nothing in it is alive: a pointer is the identifier the record holds, made into a
//pointer only when the rule asks (GetPointer), and reading it loads nothing.  The fields the evolver copied across
//(same name, declaring class and type) are taken out.
class CEvolverFields
{
friend class CEvolver;
protected:
	CEvolver*					mpcEvolver;
	CObjectClassDescription*	mpcDescription;  //In the old schema.
	CArrayEvolverField			masFields;
	CEvolverFields*				mpcOutermost;  //The record's own, which holds the record and its reader; this for it.
	filePos						miBlockStart;  //What the class's Save wrote, after the block's length and version.
	filePos						miBlockEnd;
	uint32						muiBlockVersion;
	bool						mbBlockTaken;  //Read by the rule, loaded, or dropped.

	//The outermost's only.
	CMemoryFile					mcFile;  //A copy of the record.
	CObjectReader				mcReader;
	CObjectHeader				mcHeader;
	CArrayEvolverHolder			masHolders;
	size						muiNumEmbedded;  //This object and every one embedded in it, at any depth.

public:
	bool						Init(CEvolver* pcEvolver, CObjectSchema* pcSchema, void* pvRecord, lsize uiSize);
	void						Kill(void);

	const char*					GetClassName(void);
	OIndex						GetIndex(void);
	const char*					GetName(void);

	bool						Contains(const char* szName, const char* szDeclaringClass = NULL);
	//noinspection UnusedLibraryFunction: library API: a FieldChange rule calls it; TestStandardLib and the schemas' evolver programs aren't in the analysed solutions.
	CEvolverFields*				GetEmbedded(const char* szName, const char* szDeclaringClass = NULL);
	CPointer					GetPointer(const char* szName, const char* szDeclaringClass = NULL);
	bool						GetData(const char* szName, void* pvData, size uiSize, const char* szDeclaringClass = NULL);  //As it is on disk.
	bool						GetInt32(const char* szName, int32* pi, const char* szDeclaringClass = NULL);
	//noinspection UnusedLibraryFunction: library API: a FieldChange rule calls it; TestStandardLib and the schemas' evolver programs aren't in the analysed solutions.
	bool						GetSInt(const char* szName, int* pi, const char* szDeclaringClass = NULL);
	//noinspection UnusedLibraryFunction: library API: a FieldChange rule calls it; TestStandardLib and the schemas' evolver programs aren't in the analysed solutions.
	bool						GetSize(const char* szName, size* pui, const char* szDeclaringClass = NULL);
	bool						GetString(const char* szName, CChars* psz, const char* szDeclaringClass = NULL);

	size						BlockSize(void);
	uint32						BlockVersion(void);
	//noinspection UnusedLibraryFunction: library API: a FieldChange rule calls it; TestStandardLib and the schemas' evolver programs aren't in the analysed solutions.
	CObjectReader*				ReadBlock(void);
	bool						LoadBlock(CBaseObject* pcObject);
	void						DropBlock(void);
	bool						IsBlockLeft(void);

	size						NumHolders(void);
	SEvolverHolder*				GetHolder(size uiIndex);
	size						NumEmbedded(void);

protected:
	void						InitEmbedded(CEvolver* pcEvolver, CEvolverFields* pcOutermost, CObjectClassDescription* pcDescription);
	SEvolverField*				FindData(const char* szName, size uiSize, const char* szDeclaringClass);
	bool						GetNumber(const char* szName, void* pvData, size uiSize, size uiDiskSize, EUnmanagedDisk eDisk, const char* szDeclaringClass);
	bool						Parse(CObjectSchema* pcSchema);
	bool						ParseFields(CObjectSchema* pcSchema, CArrayObjectFieldDescription* pasFields, EEvolverFieldKind eKind);
	bool						ParseHolders(CObjectSchema* pcSchema, CObjectClassDescription* pcDescription, size* puiPosition);
	SEvolverField*				Find(const char* szName, const char* szDeclaringClass, bool bTakenToo);
	SEvolverField*				Find(SObjectFieldDescription* psNow, const char* szOldName);
	CObjectReader*				SeekTo(filePos iPosition);
	bool						FailNoField(const char* szName);
};


size EvolverPrimitiveSize(const char* szClassName);


#endif // __EVOLVER_FIELDS_H__
