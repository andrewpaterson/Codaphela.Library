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
#ifndef __OBJECT_READER_H__
#define __OBJECT_READER_H__
#include "BaseLib/FileReader.h"
#include "DependentReadObjects.h"


class CObjectSchema;
class CObjects;


class CAbstractFile;
class CObjectHeader;
class CObjectIdentifier;
class CPointerHeader;
//Reads one object's stream, as CObjectWriter wrote it.  Given the schema of the file it's from (SetFileSchema), an
//object is read only if its class was found as the schema describes it (CObjects::CheckFileSchema), as the class's
//fields are then the same; its own stream, its Load's, is a block, whose version GetBlockVersion gives.
class CObjectReader : public CFileReader
{
friend class CEvolverFile;
protected:
	CDependentReadObjects*	mpcDependents;
	CFileBasic				mcFile;
	CObjectSchema*			mpcFileSchema;  //The file's, NULL for a store's record or a file without one.
	CObjectSchema*			mpcSchema;  //The store's, which names the class whose number a record's header holds; NULL for a file.
	CObjects*				mpcStoreObjects;  //Whose store the record is from, which gives the schema of the layer holding it.
	uint32					muiBlockVersion;  //Of the block being read.

public:
	bool					Init(CAbstractFile* pcFile, CDependentReadObjects* pcDependents);
	void					Kill(void);
	void					SetFileSchema(CObjectSchema* pcFileSchema);
	void					SetSchema(CObjectSchema* pcSchema);
	void					SetStoreObjects(CObjects* pcObjects);
	bool					IsDescribed(void) const;
	bool					HasBlocks(void) const;
	uint32					GetBlockVersion(void) const;
	uint32					SetBlockVersion(uint32 uiVersion);
	bool					BeginBlock(filePos* piEnd, uint32* puiOuterVersion);
	bool					EndBlock(filePos iEnd, uint32 uiOuterVersion);

	CBaseObject*	Read(void);

	bool			ReadHeapFroms(CBaseObject* pcThis);
	bool			ReadSchema(CObjectSchema* pcSchema);
	bool			ReadStoredHeapFroms(CBaseObject* pcThis);

	bool			ReadPointer(CPointer* ppObject);
	bool			ReadIdentifier(CObjectIdentifier* pcPointerHeader);
	bool			ReadPointerHeader(CPointerHeader* pcHeader);
	bool			ReadObjectHeader(CObjectHeader* pcObjectHeader);
	bool			ReadDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining, bool* pbMissing = NULL);
	bool			SkipDependent(void);
	bool			ReadReverseDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining);

protected:
	lsize			Read(void* pvDest, lsize iSize, lsize iCount) override;
};


#endif // __OBJECT_READER_H__

