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
#ifndef __OBJECT_SCHEMA_H__
#define __OBJECT_SCHEMA_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/MapIntTemplate.h"
#include "BaseLib/IndexedGeneral.h"
#include "BaseLib/HashMapString.h"
#include "ObjectFileGeneral.h"
#include "ObjectDescriptions.h"


class CBaseObject;


//The schema object's record: in every store at the same index and under the same name, so that layers' schemas are
//one object as any index they share is.  The index is the largest there is, which the index sequence stops short of;
//no object's name starts with '@'.
#define SCHEMA_O_INDEX			MAX_O_INDEX
#define SCHEMA_OBJECT_NAME		"@Schema"

//The merges of the store's last evolution (CEvolver::Merged), kept for the run of each layer made over it: its own
//record, below the schema's, which only an evolver reads.  From FIRST_RESERVED_O_INDEX on, a record is the store's own
//and not an object; TOMBSTONES_RESERVED_O_INDEX is one and never used, as a layer's tombstones marker is made from it.
#define MERGES_O_INDEX			(MAX_O_INDEX - 1)
#define MERGES_OBJECT_NAME		"@Merges"

//How far a garbage collection's deleting is (CGarbageCollector), while one is under way or was stopped.
#define GARBAGE_RUN_O_INDEX		(MAX_O_INDEX - 3)
#define GARBAGE_RUN_OBJECT_NAME	"@Garbage"
#define FIRST_RESERVED_O_INDEX	GARBAGE_RUN_O_INDEX

//What the schema object's own data starts with, and the version of its layout, which is frozen: a later layout is a
//new number, and the old ones are still read.
#define OBJECT_SCHEMA			OBJECT_FILE_MAGIC('S', 'C', 'H')
#define OBJECT_SCHEMA_FORMAT	1

//A store holds no class of this number: GetClassType's answer for a class it doesn't hold.
#define SCHEMA_NO_CLASS_TYPE	0


//A field's size on disk on every build, an int's and a size's; a raw pointer's is OBJECT_DESCRIPTION_POINTER_SIZE.
#define OBJECT_SCHEMA_INT_SIZE	4
#define OBJECT_SCHEMA_SIZE_SIZE	8

//How deep embedded objects are followed before a schema is taken to be broken (one embedding itself).
#define OBJECT_SCHEMA_MAX_DEPTH	64


//Design page: Docs/libraries/standardlib/objects.md
//A store's schema: the name of the schema whose store it is, its classes' major version and the minor
//version of the program that last wrote to it, the sizes its fields have on disk, the next class number it gives,
//the mark of an evolution under way, and the description and number of every class stored in it.  It writes and reads
//itself by hand in a layout that is never checked against a schema (Write, Read).
class CObjectSchema
{
protected:
	CChars										mszName;
	uint32										muiMajorVersion;
	uint32										muiMinorVersion;
	uint32										muiIntSize;  //On disk, the same whichever build wrote it: of an int,
	uint32										muiSizeSize;  //a size,
	uint32										muiPointerSize;  //and a pointer.
	uint32										muiNextClassType;  //The number the next class new to the store takes.
	bool										mbEvolving;  //Marked by the evolver's first batch, from muiEvolvingFrom to muiEvolvingTo.
	uint32										muiEvolvingFrom;
	uint32										muiEvolvingTo;
	CArrayTemplatePtr<CObjectClassDescription>	mapcClasses;
	CArrayTemplate<uint32>						mauiClassTypes;  //Each of mapcClasses' numbers.
	CHashMapString<int32>						mcIndices;  //Of each class in mapcClasses, by its name.
	CMapIntTemplate<int32>						mcIndicesByType;  //And by its number.

public:
	void						Init(void);
	void						Init(const char* szName, uint32 uiMajorVersion, uint32 uiMinorVersion);
	void						Kill(void);

	bool						Write(CFileWriter* pcFile);
	bool						Read(CFileReader* pcFile);

	const char*					GetName(void);
	uint32						GetMajorVersion(void);
	uint32						GetMinorVersion(void);
	void						SetIdentity(const char* szName, uint32 uiMajorVersion, uint32 uiMinorVersion);
	void						SetMinorVersion(uint32 uiMinorVersion);

	bool						HasSizesOnDisk(void);
	void						AppendSizes(CChars* psz);
	static void					AppendSizesOnDisk(CChars* psz);

	bool						IsEvolving(void);
	uint32						GetEvolvingFrom(void);
	uint32						GetEvolvingTo(void);
	void						MarkEvolving(uint32 uiFromMajorVersion, uint32 uiToMajorVersion);
	void						ClearEvolving(void);

	uint32						GetClassType(const char* szClassName);
	uint32						TakeNextClassType(void);
	uint32						GetNextClassType(void);
	size						NumClasses(void);
	CObjectClassDescription*	GetClass(size uiIndex);
	CObjectClassDescription*	GetClass(const char* szClassName);
	uint32						GetClassTypeAt(size uiIndex);
	const char*					GetClassName(uint32 uiClassType);
	static const char*			StaticClassName(void);
	bool						AddClass(uint32 uiClassType, CObjectClassDescription* pcDescription);
	bool						AddObjectClasses(CBaseObject* pcObject, bool* pbAdded);
	void						RenameClass(const char* szOldName, const char* szNewName);
	bool						RemoveClass(const char* szClassName);
	bool						ReplaceClass(CObjectClassDescription* pcDescription);
	bool						CountObjects(CObjectClassDescription* pcDescription, size* puiCount);

protected:
	bool						AddObjects(CObjectClassDescription* pcDescription, size* puiCount, size uiDepth);
	void						Clear(void);
	void						Reindex(void);
	void						SetSizesOnDisk(void);
};


#endif // __OBJECT_SCHEMA_H__

