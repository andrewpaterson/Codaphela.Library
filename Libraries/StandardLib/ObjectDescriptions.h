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
#ifndef __OBJECT_DESCRIPTIONS_H__
#define __OBJECT_DESCRIPTIONS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/Chars.h"
#include "BaseLib/DataTypes.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashMapString.h"


class CBaseObject;
class CClass;
class CField;


//One field of a described class, as it was written: its name and what's needed to read it, or to pass over it.
struct SObjectFieldDescription
{
	CChars			szName;
	CChars			szClass;  //An embedded object's class, or a primitive's ("Int32"); empty for the rest.
	EPrimitiveType	eType;  //An unmanaged field's type,
	uint32			uiElementSize;  //its element's size,
	uint32			uiLength;  //and how many elements.

	void	Init(const char* szFieldName, const char* szClassName, EPrimitiveType eFieldType, uint32 uiFieldElementSize, uint32 uiFieldLength);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
	bool	Equals(SObjectFieldDescription* psOther);
	CField*	FindIn(CClass* pcClass);
};


typedef CArrayTemplate<SObjectFieldDescription>	CArrayObjectFieldDescription;


//A class as an object of it was written to a file with field descriptions: the fields its Class() declares, in the
//order CBaseObject::SaveManaged writes them, its embedded objects first, then its pointers, its primitives and its
//unmanaged fields.
class CObjectClassDescription
{
public:
	CChars							mszName;
	CArrayObjectFieldDescription	macEmbedded;
	CArrayObjectFieldDescription	macPointers;
	CArrayObjectFieldDescription	macPrimitives;
	CArrayObjectFieldDescription	macUnmanaged;

	void	Init(const char* szName);
	void	Init(CBaseObject* pcObject);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
};


//Design page: Docs/libraries/standardlib/objects.md
//The descriptions of the classes of the objects in a file with field descriptions (objects.md, "Files that describe
//themselves").  Writing, each object's class is added as the object is written, with the classes of the objects
//embedded in it, and the object says which it is by its index; the descriptions are written once, after every object.
//Reading, they're read first and each object is read by its class's.
class CObjectDescriptions
{
protected:
	CArrayTemplatePtr<CObjectClassDescription>	mapcClasses;
	CHashMapString<int32>						mcIndices;  //Of each class in mapcClasses, by its name.

public:
	void						Init(void);
	void						Kill(void);

	int32						Add(CBaseObject* pcObject);
	CObjectClassDescription*	Get(int32 iIndex);
	CObjectClassDescription*	Get(const char* szClassName);
	size						NumClasses(void);

	bool						Write(CFileWriter* pcFile);
	bool						Read(CFileReader* pcFile);

protected:
	void						Clear(void);
	int32						IndexOf(const char* szClassName);
};


#endif // __OBJECT_DESCRIPTIONS_H__

