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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "BaseLib/DataTypes.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"


class CBaseObject;
class CClass;
class CField;


//The element size a raw pointer field is described with on every build: a pointer of the 64 bit build, whose files
//every build writes.  The field isn't saved.
#define OBJECT_DESCRIPTION_POINTER_SIZE	8


//One field of a described class, as it was written: its name and what's needed to read it, or to pass over it.
struct SObjectFieldDescription
{
	CChars			szName;
	CChars			szClass;  //An embedded object's class, a primitive's ("Int32"), or the class a pointer is declared to point to in full ("CArray<CFoo>"); empty for the rest.
	CChars			szDeclaringClass;  //The class whose Class() declares it: a base's or the class's own.
	EPrimitiveType	eType;  //An unmanaged field's type,
	uint32			uiElementSize;  //its element's size on disk,
	uint32			uiLength;  //and how many elements.

	void	Init(const char* szFieldName, const char* szClassName, EPrimitiveType eFieldType, uint32 uiFieldElementSize, uint32 uiFieldLength, const char* szDeclaringClassName = "");
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
	bool	Equals(SObjectFieldDescription* psOther);
};


typedef CArrayTemplate<SObjectFieldDescription>	CArrayObjectFieldDescription;


//Whether a class as it is now was found to be as a schema describes it (CObjectClassDescription::meMatch).
enum EObjectClassMatch
{
	OCM_Unchecked,	//It hasn't been checked yet.
	OCM_Matches,
	OCM_Differs,	//Its fields, or the version of its Save's block, aren't as written: the store or file doesn't read.
};


//A class as an object of it was written to a store or a file, kept in its schema (CObjectSchema): the fields its
//Class() declares, in the order CBaseObject::SaveManaged writes them, its embedded objects first, then its pointers,
//its primitives and its unmanaged fields, and the version of what its Save writes (CBaseObject::SaveVersion).  A store
//or file reads only with its classes as they were written, field for field and in order, their Saves' versions the
//same (objects.md, "Files hold their schema"): Differs says how a class as it is now isn't.
class CObjectClassDescription
{
public:
	CChars							mszName;
	uint32							muiSaveVersion;
	CArrayChars						maszBases;  //The classes it derives from that declare its fields, the nearest first.
	CArrayObjectFieldDescription	macEmbedded;
	CArrayObjectFieldDescription	macPointers;
	CArrayObjectFieldDescription	macPrimitives;
	CArrayObjectFieldDescription	macUnmanaged;
	EObjectClassMatch				meMatch;  //Not written: what reading found.

	void	Init(const char* szName);
	void	Init(CBaseObject* pcObject);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
	bool	Differs(CObjectClassDescription* pcNow, CChars* pszDifference);
	bool	OwnFieldsDiffer(CObjectClassDescription* pcOld);
};


void FreeClassDescriptions(CArrayTemplatePtr<CObjectClassDescription>* papcClasses);


#endif // __OBJECT_DESCRIPTIONS_H__

