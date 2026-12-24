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
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/PointerRemapper.h"
#include "Class.h"
#include "Classes.h"
#include "UnmanagedField.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnmanagedField::Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, const char* szName)
{
	Init(eType, iOffset, pcContainingClass, 1, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnmanagedField::Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, size uiLength, const char* szName)
{
	CClasses*	pcClasses;
	CClass*		pcFieldClass;

	pcClasses = pcContainingClass->GetClasses();
	pcFieldClass = pcClasses->GetValid(eType);
	CField::Init(pcFieldClass, iOffset, pcContainingClass, szName);
	meType = eType;
	meDisk = UD_AsMemory;
	if (pcFieldClass != NULL)
	{
		muiElementSize = pcFieldClass->GetSizeOf();
		muiLength = uiLength;
	}
	else
	{
		//GetValid has reported it.  The field is kept, named, but has nothing to save.
		muiElementSize = 0;
		muiLength = 0;
	}
	muiDiskElementSize = muiElementSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnmanagedField::Init(EPrimitiveType eType, ptrdiff_t iOffset, CClass* pcContainingClass, size uiElementSize, size uiLength, const char* szName)
{
	CClasses*	pcClasses;
	CClass*		pcFieldClass;

	pcClasses = pcContainingClass->GetClasses();
	pcFieldClass = pcClasses->Get(eType);
	CField::Init(pcFieldClass, iOffset, pcContainingClass, szName);
	meType = eType;
	meDisk = UD_AsMemory;
	muiElementSize = uiElementSize;
	muiDiskElementSize = uiElementSize;
	muiLength = uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// A field whose elements are uiElementSize bytes in this build and
// written as uiDiskElementSize bytes of eDiskType, the way eDisk says.
//
//////////////////////////////////////////////////////////////////////////
void CUnmanagedField::Init(EPrimitiveType eDiskType, EUnmanagedDisk eDisk, ptrdiff_t iOffset, CClass* pcContainingClass, size uiElementSize, size uiDiskElementSize, size uiLength, const char* szName)
{
	Init(eDiskType, iOffset, pcContainingClass, uiElementSize, uiLength, szName);
	meDisk = eDisk;
	muiDiskElementSize = uiDiskElementSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnmanagedField::Kill(void)
{
	CField::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnmanagedField::IsArray(void) const
{
	return muiLength > 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnmanagedField::GetLength(void) const
{
	return muiLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnmanagedField::GetSizeOf(void) const
{
	return muiElementSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnmanagedField::GetDiskSizeOf(void) const
{
	return muiDiskElementSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EUnmanagedDisk CUnmanagedField::GetDisk(void) const
{
	return meDisk;
}


//////////////////////////////////////////////////////////////////////////
//
// What the field was registered as, which decides how it is saved (see
// CBaseObject::SaveUnmanagedField).  U_Data has no class of its own.
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType CUnmanagedField::GetType(void) const
{
	return meType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnmanagedField::IsUnmanaged(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CUnmanagedField::GetData(CBaseObject* pcFieldContainer)
{
	return RemapSinglePointer(pcFieldContainer, muiOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnmanagedField::GetNameOffset(void) const
{
	return sizeof(CUnmanagedField);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool UnmanagedTypeIsWritten(EPrimitiveType eType)
{
	return (eType != PT_Pointer) && (eType != PT_Undefined) && (eType != PT_void);
}


//////////////////////////////////////////////////////////////////////////
//
// The largest unsigned number uiBytes bytes hold.
//
//////////////////////////////////////////////////////////////////////////
static uint64 UnmanagedAllOnes(size uiBytes)
{
	if (uiBytes >= sizeof(uint64))
	{
		return ~(uint64)0;
	}
	return ((uint64)1 << (uiBytes * 8)) - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The signed number in the low uiBytes bytes of ui, as 64 bits.
//
//////////////////////////////////////////////////////////////////////////
static uint64 UnmanagedSignExtend(uint64 ui, size uiBytes)
{
	uint64	uiOnes;

	uiOnes = UnmanagedAllOnes(uiBytes);
	if (ui & ((uiOnes >> 1) + 1))
	{
		return ui | ~uiOnes;
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Every machine these build for is little-endian, so a number's low
// bytes are its first.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: writing and reading go the opposite ways, and refuse different values.
bool WriteUnmanagedElements(CFileWriter* pcFile, const void* pvData, size uiElementSize, size uiDiskElementSize, EUnmanagedDisk eDisk, size uiLength)
{
	size	i;
	uint64	ui;
	uint64	uiDiskOnes;

	if (eDisk == UD_Unchecked)
	{
		return false;
	}
	if ((eDisk == UD_AsMemory) || (uiElementSize == uiDiskElementSize))
	{
		return pcFile->WriteData(pvData, (lsize)uiLength * uiElementSize);
	}
	if (eDisk == UD_Sizes)
	{
		return WriteUnmanagedElements(pcFile, pvData, sizeof(size), sizeof(uint64), UD_Size, uiLength * (uiElementSize / sizeof(size)));
	}
	if ((uiElementSize > sizeof(uint64)) || (uiDiskElementSize > sizeof(uint64)))
	{
		return false;
	}

	uiDiskOnes = UnmanagedAllOnes(uiDiskElementSize);
	for (i = 0; i < uiLength; i++)
	{
		ui = 0;
		memcpy(&ui, RemapSinglePointer(pvData, (ptrdiff_t)((lsize)i * uiElementSize)), uiElementSize);
		if (eDisk == UD_Signed)
		{
			ui = UnmanagedSignExtend(ui, uiElementSize);
			if (UnmanagedSignExtend(ui & uiDiskOnes, uiDiskElementSize) != ui)
			{
				return false;
			}
		}
		else if (eDisk == UD_Size)
		{
			if (ui == UnmanagedAllOnes(uiElementSize))
			{
				ui = uiDiskOnes;
			}
			else if (ui >= uiDiskOnes)
			{
				return false;
			}
		}
		else if (ui > uiDiskOnes)
		{
			return false;
		}
		ReturnOnFalse(pcFile->WriteData(&ui, uiDiskElementSize));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of WriteUnmanagedElements.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: writing and reading go the opposite ways, and refuse different values.
bool ReadUnmanagedElements(CFileReader* pcFile, void* pvData, size uiElementSize, size uiDiskElementSize, EUnmanagedDisk eDisk, size uiLength, bool* pbTooBig)
{
	size	i;
	uint64	ui;
	uint64	uiOnes;

	*pbTooBig = false;
	if (eDisk == UD_Unchecked)
	{
		return false;
	}
	if ((eDisk == UD_AsMemory) || (uiElementSize == uiDiskElementSize))
	{
		return pcFile->ReadData(pvData, (lsize)uiLength * uiElementSize);
	}
	if (eDisk == UD_Sizes)
	{
		return ReadUnmanagedElements(pcFile, pvData, sizeof(size), sizeof(uint64), UD_Size, uiLength * (uiElementSize / sizeof(size)), pbTooBig);
	}
	if ((uiElementSize > sizeof(uint64)) || (uiDiskElementSize > sizeof(uint64)))
	{
		return false;
	}

	uiOnes = UnmanagedAllOnes(uiElementSize);
	for (i = 0; i < uiLength; i++)
	{
		ui = 0;
		ReturnOnFalse(pcFile->ReadData(&ui, uiDiskElementSize));
		if (eDisk == UD_Signed)
		{
			ui = UnmanagedSignExtend(ui, uiDiskElementSize);
			if (UnmanagedSignExtend(ui & uiOnes, uiElementSize) != ui)
			{
				*pbTooBig = true;
				return false;
			}
		}
		else if (eDisk == UD_Size)
		{
			if (ui == UnmanagedAllOnes(uiDiskElementSize))
			{
				ui = uiOnes;
			}
			else if (ui >= uiOnes)
			{
				*pbTooBig = true;
				return false;
			}
		}
		else if (ui > uiOnes)
		{
			*pbTooBig = true;
			return false;
		}
		memcpy(RemapSinglePointer(pvData, (ptrdiff_t)((lsize)i * uiElementSize)), &ui, uiElementSize);
	}
	return true;
}

