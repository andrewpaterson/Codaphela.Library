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
#include "ObjectDescriptions.h"


class CAbstractFile;
class CObjectHeader;
class CObjectIdentifier;
class CPointerHeader;
//Reads one object's stream, as CObjectWriter wrote it.  Given the field descriptions of the file it's from
//(SetDescriptions), an object written with them is read by its class's (CBaseObject::LoadDescribed): a field the class
//still has is read into it, by name, and one it has lost is passed over; its own stream, its Load's, is a block, whose
//version GetBlockVersion gives while it's read.
class CObjectReader : public CFileReader
{
protected:
	CDependentReadObjects*	mpcDependents;
	CFileBasic				mcFile;
	CObjectDescriptions*	mpcDescriptions;  //The file's, NULL for a file without them.
	uint32					muiBlockVersion;  //Of the block being read.

public:
	bool					Init(CAbstractFile* pcFile, CDependentReadObjects* pcDependents);
	void					Kill(void);
	void					SetDescriptions(CObjectDescriptions* pcDescriptions);
	bool					IsDescribed(void) const;
	CObjectDescriptions*	GetDescriptions(void);
	//noinspection UnusedLibraryFunction: called by a class's Load whose Save has changed (TestStandardLib's CDescribedTwo), which the analysed solutions don't build.
	uint32					GetBlockVersion(void) const;
	uint32					SetBlockVersion(uint32 uiVersion);
	bool					BeginBlock(filePos* piEnd, uint32* puiOuterVersion);
	bool					EndBlock(filePos iEnd, uint32 uiOuterVersion);
	bool					SkipDescribed(CObjectClassDescription* pcDescription);
	bool					SkipPointer(void);
	bool					SkipPrimitive(const char* szClassName);
	bool					SkipUnmanaged(SObjectFieldDescription* psField);
	bool					SkipBlock(void);

	CBaseObject*	Read(void);

	bool			ReadHeapFroms(CBaseObject* pcThis);
	bool			ReadStoredHeapFroms(CBaseObject* pcThis);

	bool			ReadPointer(CPointer* ppObject);
	bool			ReadIdentifier(CObjectIdentifier* pcPointerHeader);
	bool			ReadPointerHeader(CPointerHeader* pcHeader);
	bool			ReadObjectHeader(CObjectHeader* pcObjectHeader);
	bool			ReadDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining);
	bool			ReadReverseDependent(CEmbeddedObject** ppcObjectPtr, CBaseObject* pcContaining);

protected:
	lsize			Read(void* pvDest, lsize iSize, lsize iCount) override;
	int32			ReadDescriptionIndex(void);
};


#endif // __OBJECT_READER_H__

