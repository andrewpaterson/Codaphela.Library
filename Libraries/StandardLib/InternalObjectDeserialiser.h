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
#ifndef __INTERNAL_OBJECT_DESERIALISER__
#define __INTERNAL_OBJECT_DESERIALISER__
#include "BaseLib/DataConnection.h"
#include "BaseLib/StackMemory.h"
#include "NamedIndexedObjects.h"
#include "DependentReadObjects.h"
#include "SerialisedObject.h"


//A record read from the database: most fit on the stack.
typedef CStackMemory<2 KB>	CRecordMemory;


//The Internal Object Deserialiser only deserialises objects out of the CObjects database.
//  The index in the header is assumed to match the database index key.
//  The name in the header is assumed to match the database name key.


class CSerialisedObject;
class CInternalObjectDeserialiser : public CDependentReadObjects
{
protected:
	CDataConnection*		mpcDataConnection;
	CNamedIndexedObjects*	mpcMemory;
	CObjects*				mpcObjects;

public:
	void			Init(CObjects* pcObjects, CDataConnection* pcDataConnection, CNamedIndexedObjects* pcMemory);
	void			Kill(void);

	CBaseObject*	Read(OIndex oi);
	CBaseObject*	Read(const char* szObjectName);

	static void*	GetRecord(CDataReader* pcDataReader, OIndex oi, CRecordMemory* pcMemory, lsize* puiDataSize);

	CBaseObject*	AllocateForDeserialisation(CObjectHeader* pcHeader) override;

protected:
	CBaseObject*	GetFromMemory(CObjectIdentifier* pcIdentifier);
	CBaseObject*	GetFromMemoryOrAllocateHollow(CObjectIdentifier* pcIdentifier, uint16 uiNumEmbedded);
	CBaseObject*	AllocateHollow(CObjectIdentifier* pcIdentifier, uint16 uiNumEmbedded);
	CBaseObject*	ReadSerialised(CSerialisedObject* pcSerialised, lsize iSize);
	bool			AddDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingPtrToBeUpdated, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex, bool* pbMissing) override;
	bool			IsMissing(CObjectIdentifier* pcIdentifier);
	bool			AddReverseDependent(CObjectIdentifier* pcObjectIdentifier, CEmbeddedObject** ppcPtrToBeUpdated, CBaseObject* pcObjectContainingHeapFrom, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex) override;
};


#endif // __INTERNAL_OBJECT_DESERIALISER__

