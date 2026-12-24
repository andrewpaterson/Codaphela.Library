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
#ifndef __OBJECT_WRITER_H__
#define __OBJECT_WRITER_H__
#include "BaseLib/FileWriter.h"
#include "BaseLib/MemoryFile.h"
#include "BaseObject.h"
#include "ObjectHeader.h"
#include "DependentWriteObjects.h"


class CObjectSchema;


//Writes one object's stream: its header, then its fields and its own stream (CBaseObject::SaveManaged).  Given a file's
//schema (SetFileSchema) the object is written for a file holding one: its class is added to the schema, and its own
//stream, its Save's, is a block with its length and its class's version (BeginBlock, EndBlock).
class CObjectWriter : public CFileWriter
{
friend class CEvolverFile;
protected:
	CFileBasic					mcFile;
	CDependentWriteObjects*		mpcDependentObjects;
	CObjectSchema*				mpcFileSchema;  //The file's, NULL for a store's record or a file without one.
	CObjectSchema*				mpcSchema;  //The store's, whose numbers its records' headers hold; NULL for a file, whose records hold class names.
	CObjects*					mpcStoreObjects;  //Whose store the record is for, told of each object it points at; NULL for a file.
	bool						mbTransientAllowed;  //Saving a collection declared M_TransientEmbedded: its transient members are NULL.

public:
	bool			Init(CAbstractFile* pcFile, CDependentWriteObjects* pcDependentObjects);
	void			Kill(void);
	void			SetFileSchema(CObjectSchema* pcFileSchema);
	void			SetSchema(CObjectSchema* pcSchema);
	void			SetStoreObjects(CObjects* pcObjects);
	bool			IsDescribed(void) const;
	bool			HasBlocks(void) const;
	bool			BeginBlock(uint32 uiVersion, filePos* piStart);
	bool			EndBlock(filePos iStart);

	bool			Write(CBaseObject* pcThis);
	bool			WriteHeapFroms(CBaseObject* pcThis);
	bool			WriteSchema(CObjectSchema* pcSchema);

	bool			WritePointer(CPointer& pObject);
	bool			WritePointer(CPointer* ppObject);
	bool			WriteTransientPointer(CPointer& pObject);
	bool			WriteTransientPointer(CPointer* ppObject);
	bool			WriteDependent(CEmbeddedObject* pcBaseObject);
	bool			WriteHolder(CBaseObject* pcHolder);
	bool			AllowTransient(bool bAllowed);

protected:
	bool			WriteObjectHeader(CObjectHeader* pcHeader);
	bool			WriteIdentifier(CObjectIdentifier* pcObjectIdentifier);

	void			InitObjectHeader(CObjectHeader* pcHeader, CBaseObject* pcObject);
	void			InitIdentifier(CObjectIdentifier* pcObjectIdentifier, CBaseObject* pcObject);
	bool			WriteDependent(CEmbeddedObject* pcDependent, bool bTransientAllowed);

	lsize			Write(const void* pvSource, lsize iSize, lsize iCount) override;
};


#endif // __OBJECT_WRITER_H__

