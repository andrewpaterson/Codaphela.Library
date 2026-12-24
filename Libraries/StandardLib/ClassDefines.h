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
#ifndef __CLASS_DEFINES_H__
#define __CLASS_DEFINES_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/PrimitiveTypes.h"  // SIZE_IS_LSIZE


//Whether the enum pe points to has a signed underlying type: which way a plain enum, an int in memory, is made the four
//bytes it is on disk.
template<class E>
inline bool UnmanagedEnumIsSigned(E* pe)
{
	(void)pe;
	return (__underlying_type(E))-1 < (__underlying_type(E))1;
}


#define M_Class()			DeclaredBy(StaticClassName())  //In a Class() that declares no field, after its base's: the class is still among its derived classes' bases.
#define M_Pointer(name)		(DeclaredBy(StaticClassName()), DeclaredPointer(name, #name))
#define W_Pointer(name)		(DeclaredBy(StaticClassName()), WeakPointer(name.This(), #name))  //A Weak<M>: not counted, cleared when its object is freed, not saved.
#define M_Embedded(name)	(DeclaredBy(StaticClassName()), Embedded(&name, #name));

//A field that may hold a transient object: saved as NULL, quietly, where a transient object is held any other way is an
//error that fails the save.  Its object makes it again after a load, or is given it again (objects.md).
#define M_TransientPointer(name)	(DeclaredBy(StaticClassName()), DeclaredTransientPointer(name, #name))
#define M_TransientEmbedded(name)	(DeclaredBy(StaticClassName()), TransientEmbedded(&name, #name));  //An embedded collection whose members may be transient.

#define M_Int8(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_UInt8(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Int16(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_UInt16(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Int32(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_UInt32(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Int64(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_UInt64(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Bool(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Float32(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Float64(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Char8(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))
#define M_Char16(name)		(DeclaredBy(StaticClassName()), Primitive(&name, #name))


//Unmanaged fields are saved and loaded by CBaseObject::SaveUnmanaged, by what they are:
//  numbers, bools, chars, enums, vectors and U_Data as their bytes, so U_Data is only for plain data (no pointers, no
//  memory of its own, no virtual functions), and is saved only if DATA_OF_FIXED_WIDTH or DATA_OF_SIZES follows its
//  type's declaration (BaseLib/DataOnDisk.h);
//  U_String as its text;
//  U_Pointer and U_Unknown not at all: a pointer loads as NULL, and an unknown (a container, or anything else that
//  isn't plain data) is the class's to Save and Load if it is to be kept.
//Describe a field one way: a field the class saves itself in Save is U_Unknown (or U_Pointer), not U_Data.
#define U_Int8(name)					(DeclaredBy(StaticClassName()), UnmanagedInt8(&name, #name))
#define U_Int8Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedInt8(name, length, #name))
#define U_Int16(name)					(DeclaredBy(StaticClassName()), UnmanagedInt16(&name, #name))
#define U_Int16Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedInt16(name, length, #name))
#define U_Int32(name)					(DeclaredBy(StaticClassName()), UnmanagedInt32(&name, #name))
#define U_Int32Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedInt32(name, length, #name))
#define U_Int64(name)					(DeclaredBy(StaticClassName()), UnmanagedInt64(&name, #name))
#define U_Int64Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedInt64(name, length, #name))
#define U_SInt(name)					(DeclaredBy(StaticClassName()), UnmanagedSInt(&name, #name))
#define U_SIntArray(name, length)		(DeclaredBy(StaticClassName()), UnmanagedSInt(name, length, #name))
#define U_UInt8(name)					(DeclaredBy(StaticClassName()), UnmanagedUInt8(&name, #name))
#define U_UInt8Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedUInt8(name, length, #name))
#define U_UInt16(name)					(DeclaredBy(StaticClassName()), UnmanagedUInt16(&name, #name))
#define U_UInt16Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedUInt16(name, length, #name))
#define U_UInt32(name)					(DeclaredBy(StaticClassName()), UnmanagedUInt32(&name, #name))
#define U_UInt32Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedUInt32(name, length, #name))
#define U_UInt64(name)					(DeclaredBy(StaticClassName()), UnmanagedUInt64(&name, #name))
#define U_UInt64Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedUInt64(name, length, #name))
#define U_SUInt(name)					(DeclaredBy(StaticClassName()), UnmanagedSUInt(&name, #name))
#define U_SUIntArray(name, length)		(DeclaredBy(StaticClassName()), UnmanagedSUInt(name, length, #name))
#define U_Size(name)					(DeclaredBy(StaticClassName()), UnmanagedSize(&name, #name))
#define U_SizeArray(name, length)		(DeclaredBy(StaticClassName()), UnmanagedSize(name, length, #name))
#define U_LSize(name)					(DeclaredBy(StaticClassName()), UnmanagedLSize(&name, #name))
#define U_Float32(name)					(DeclaredBy(StaticClassName()), UnmanagedFloat(&name, #name))
#define U_Float32Array(name, length)	(DeclaredBy(StaticClassName()), UnmanagedFloat(name, length, #name))
#define U_Float64(name)					(DeclaredBy(StaticClassName()), UnmanagedFloat(&name, #name))
#define U_Float64Array(name, length)	(DeclaredBy(StaticClassName()), UnmanagedFloat(name, length, #name))
#define U_Float96(name)					(DeclaredBy(StaticClassName()), UnmanagedFloat(&name, #name))
#define U_Float96Array(name, length)	(DeclaredBy(StaticClassName()), UnmanagedFloat(name, length, #name))
#define U_Char(name)					(DeclaredBy(StaticClassName()), UnmanagedChar(&name, #name))
#define U_CharArray(name, length)		(DeclaredBy(StaticClassName()), UnmanagedChar(name, length, #name))
#define U_Char16(name)					(DeclaredBy(StaticClassName()), UnmanagedChar(&name, #name))
#define U_Char16Array(name, length)		(DeclaredBy(StaticClassName()), UnmanagedChar(name, length, #name))
#define U_Bool(name)					(DeclaredBy(StaticClassName()), UnmanagedBool(&name, #name))
#define U_BoolArray(name, length)		(DeclaredBy(StaticClassName()), UnmanagedBool(name, length, #name))

#define U_Enum(name)					(DeclaredBy(StaticClassName()), UnmanagedEnum(&name, sizeof(name), UnmanagedEnumIsSigned(&name), #name))
//A size whose values have names (SupportLib's EChannel): saved as an enum of a size's width.
#define U_EnumSize(name)				(DeclaredBy(StaticClassName()), UnmanagedEnumSize(&name, #name))

#define U_String(name)					(DeclaredBy(StaticClassName()), UnmanagedString(&name, #name))  /* CChars or CCharsImmutable */
#define U_Number(name)					(DeclaredBy(StaticClassName()), UnmanagedNumber(&name, #name))
#define U_Date(name)					(DeclaredBy(StaticClassName()), UnmanagedDate(&name, #name))

#define U_Data(type, name)				(DeclaredBy(StaticClassName()), UnmanagedData(&name, sizeof(type), SDataOnDisk<type>::FileSize, SDataOnDisk<type>::NumSizes, #name))
#define U_Unknown(type, name)			(DeclaredBy(StaticClassName()), UnmanagedUnknown(&name, sizeof(type), #name))
#define U_Pointer(name)					(DeclaredBy(StaticClassName()), UnmanagedPointer((void**)&name, #name))


#define U_2Float32(name)				(DeclaredBy(StaticClassName()), Unmanaged2Float(&name, #name))
#define U_2Float32Array(name, length)	(DeclaredBy(StaticClassName()), Unmanaged2Float(name, length, #name))
#define U_3Float32(name)				(DeclaredBy(StaticClassName()), Unmanaged3Float(&name, #name))
#define U_3Float32Array(name, length)	(DeclaredBy(StaticClassName()), Unmanaged3Float(name, length, #name))
#define U_4Float32(name)				(DeclaredBy(StaticClassName()), Unmanaged4Float(&name, #name))
#define U_4Float32Array(name, length)	(DeclaredBy(StaticClassName()), Unmanaged4Float(name, length, #name))
#define U_4x4Float32(name)				(DeclaredBy(StaticClassName()), Unmanaged4x4Float(&name, #name))
#define U_4x4Float32Array(name, length)	(DeclaredBy(StaticClassName()), Unmanaged4x4Float(name, length, #name))

#define U_2Int32(name)					(DeclaredBy(StaticClassName()), Unmanaged2Int(&name, #name))
#define U_2Int32Array(name, length)		(DeclaredBy(StaticClassName()), Unmanaged2Int(name, length, #name))
#define U_3Int32(name)					(DeclaredBy(StaticClassName()), Unmanaged3Int(&name, #name))
#define U_3Int32Array(name, length)		(DeclaredBy(StaticClassName()), Unmanaged3Int(name, length, #name))
#define U_4Int32(name)					(DeclaredBy(StaticClassName()), Unmanaged4Int(&name, #name))
#define U_4Int32Array(name, length)		(DeclaredBy(StaticClassName()), Unmanaged4Int(name, length, #name))


#endif // __CLASS_DEFINES_H__

