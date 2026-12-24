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
#ifndef __UNMANAGED_FIELD_H__
#define __UNMANAGED_FIELD_H__
#include "Field.h"


//How an unmanaged field's elements are written.  A store or a file is the same whichever build wrote it
//(objects.md, "Every build writes the same"), so a field whose size in memory depends on the build has one size on
//disk, the 64 bit PC's.
enum EUnmanagedDisk
{
	UD_AsMemory,	//Its bytes as they are: a type of one width on every build.
	UD_Signed,		//A signed integer of the build's width (an int, a plain enum): 4 bytes on disk.
	UD_Unsigned,	//An unsigned one (a uint, a plain enum with no negative value): 4 bytes on disk.
	UD_Size,		//A size or an lsize: 8 bytes on disk, where all ones (MAX_SIZE, MAX_LSIZE) is all ones too.
	UD_Sizes,		//A struct of nothing but sizes, each as UD_Size (DATA_OF_SIZES).
	UD_Unchecked,	//Nothing says it is the same on every build (SDataOnDisk): it isn't saved, which is an error.
};


class CBaseObject;
class CFileReader;
class CFileWriter;
class CUnmanagedField : public CField
{
CONSTRUCTABLE(CUnmanagedField)
protected:
	size			muiLength;
	size			muiElementSize;  //In memory.
	size			muiDiskElementSize;  //As written, which a class's description gives.
	EPrimitiveType	meType;  //As written too: an int is a PT_int32 and a size a PT_uint64 on every build.
	EUnmanagedDisk	meDisk;

public:
	void		Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, const char* szName);
	void		Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, size uiLength, const char* szName);
	void		Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, size uiElementSize, size uiLength, const char* szName);
	//noinspection LongParameterList: a field in memory and on disk, given by CClass::Unmanaged only.
	void		Init(EPrimitiveType eDiskType, EUnmanagedDisk eDisk, ptrdiff_t iOffset, CClass* pcContainingClass, size uiElementSize, size uiDiskElementSize, size uiLength, const char* szName);
	void		Kill(void) override;

	bool		IsArray(void) const override;
	size		GetLength(void) const;
	bool		IsUnmanaged(void) const override;
	void*		GetData(CBaseObject* pcFieldContainer);
	size		GetSizeOf(void) const override;
	size		GetDiskSizeOf(void) const;
	EUnmanagedDisk	GetDisk(void) const;
	EPrimitiveType	GetType(void) const;
	size		GetNameOffset(void) const override;
};


//An unmanaged field of eType is written by CBaseObject::SaveUnmanagedField: not a pointer, nor undefined or void, whose
//values mean nothing in a file.
bool	UnmanagedTypeIsWritten(EPrimitiveType eType);

//uiLength elements at pvData, each uiElementSize bytes in memory, written as uiDiskElementSize bytes each the way eDisk
//says, and read back.  A value read that this build's element can't hold fails the read with *pbTooBig set: it is
//never cut short.  All ones in a size is "none" (MAX_SIZE), so the largest size an element holds is one less.
bool	WriteUnmanagedElements(CFileWriter* pcFile, const void* pvData, size uiElementSize, size uiDiskElementSize, EUnmanagedDisk eDisk, size uiLength);
bool	ReadUnmanagedElements(CFileReader* pcFile, void* pvData, size uiElementSize, size uiDiskElementSize, EUnmanagedDisk eDisk, size uiLength, bool* pbTooBig);


#endif // __UNMANAGED_FIELD_H__

