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
#ifndef __CLASS_H__
#define __CLASS_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayVoidPtr.h"
#include "BaseLib/ArrayTemplateEmbedded.h"
#include "BaseLib/LinkedListBlock.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/Number.h"
#include "BaseLib/Date.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Int32Vec4.h"
#include "Integer.h"
#include "Float.h"
#include "Character.h"
#include "PrimitiveVoid.h"
#include "PointerField.h"
#include "WeakPointerField.h"
#include "EmbeddedObjectField.h"
#include "PrimitiveField.h"
#include "UnmanagedField.h"


#define CLASS_FLAGS_UNMANAGED		0x01
#define CLASS_FLAGS_PRIMITIVE		0x02
#define CLASS_FLAGS_COMPLETE		0x04
#define CLASS_FLAGS_SYSTEM			0x08
#define CLASS_FLAGS_HAS_NES			0x10
#define CLASS_FLAGS_TRANSIENT		0x20  //Its objects exist only while the program runs: never saved, written as NULL wherever they are pointed to.
#define CLASS_FLAGS_DEPRECATED		0x40  //To be deleted from the source: its objects load, and saving one fails.


class CPointer;
class CBaseObject;
class CPrimitiveObject;
class CClasses;
class CClass : public CPostMalloc<CField>
{
protected:
	CChars				mszClassName;
	size				muiSize;
	EPrimitiveType		meType;
	uint16				muiFlags;
	CClasses*			mpcClassesThisIn;

	CLinkedListBlock	macFields;

	CArrayVoidPtr		mapcPointers;
	CArrayVoidPtr		mapcWeakPointers;
	CArrayVoidPtr		mapcEmbeddedObjects;
	CArrayVoidPtr		mapcPrimitives;
	CArrayVoidPtr		mapcUnmanaged;

	const char*			mszDeclaring;  //The class whose Class() is declaring fields now (DeclaredBy), NULL before any.
	CArrayVoidPtr		mapszDeclaring;  //Each class that declared a field, as const char*, in the order they did: bases first.

public:
	void					Init(const char* szClassName, size uiSize, EPrimitiveType eType, CClasses* pcClasses);
	void					Kill(void);
	void					DeclaredBy(const char* szClassName);
	size					NumBases(void);
	const char*				GetBase(size uiIndex);

	void					Complete(void);

	CPointerField*			Pointer(CBaseObject* pcThis, CPointer* ppPointer, const char* szFieldName);
	CWeakPointerField*		WeakPointer(CBaseObject* pcThis, CWeakPointer* pcPointer, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, CPrimitiveObject* pcPrimitive, void* pvPrimitive, const char* szFieldName);
	CEmbeddedObjectField*	Embedded(CBaseObject* pcThis, CBaseObject* pcObject, const char* szFieldName);

	CClasses*				GetClasses(void) const;
	const char*				GetName(void) const;
	EPrimitiveType			GetType(void) const;
	size					GetSizeOf(void) const;

	CField*					GetField(const char* szFieldName);

	void					Unmanaged(void);
	void					System(void);
	void					Primitive(void);
	void					Nes(void);
	void					Transient(void);
	void					Deprecated(void);

	bool					IsComplete(void) const;
	bool					IsUnmanaged(void) const;
	bool					IsPrimitive(void) const;
	bool					HasNes(void) const;
	bool					IsTransient(void) const;
	bool					IsDeprecated(void) const;

	CArrayVoidPtr*			GetPointerFields(void);
	CArrayVoidPtr*			GetWeakPointerFields(void);
	CArrayVoidPtr*			GetEmbeddedObjectFields(void);
	CArrayVoidPtr*			GetPrimitiveFields(void);
	CArrayVoidPtr*			GetUnmanagedFields(void);

	CClass*					GetClass(EPrimitiveType eType);

	CUnmanagedField*		AddUnmanaged(const char* szFieldName);
	CPrimitiveField*		AddPrimitive(const char* szFieldName);

public:
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Int8* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, UInt8* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Int16* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, UInt16* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Int32* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, UInt32* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Int64* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, UInt64* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Bool* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Float32* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Float64* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Char8* pcPrimitive, const char* szFieldName);
	CPrimitiveField*		Primitive(CBaseObject* pcThis, Char16* pcPrimitive, const char* szFieldName);

	void					UnmanagedInt8(CBaseObject* pcThis, int8* pc, const char* szFieldName);
	void					UnmanagedInt8(CBaseObject* pcThis, int8* pac, size uiLength, const char* szFieldName);
	void					UnmanagedInt16(CBaseObject* pcThis, int16* pi, const char* szFieldName);
	void					UnmanagedInt16(CBaseObject* pcThis, int16* pai, size uiLength, const char* szFieldName);
	void					UnmanagedInt32(CBaseObject* pcThis, int32* pi, const char* szFieldName);
	void					UnmanagedInt32(CBaseObject* pcThis, int32* pai, size uiLength, const char* szFieldName);
	void					UnmanagedInt64(CBaseObject* pcThis, int64* pi, const char* szFieldName);
	void					UnmanagedInt64(CBaseObject* pcThis, int64* pai, size uiLength, const char* szFieldName);
	void					UnmanagedSInt(CBaseObject* pcThis, int* pi, const char* szFieldName);
	void					UnmanagedSInt(CBaseObject* pcThis, int* pai, size uiLength, const char* szFieldName);
	void					UnmanagedUInt8(CBaseObject* pcThis, uint8* pc, const char* szFieldName);
	void					UnmanagedUInt8(CBaseObject* pcThis, uint8* pac, size uiLength, const char* szFieldName);
	void					UnmanagedUInt16(CBaseObject* pcThis, uint16* pi, const char* szFieldName);
	void					UnmanagedUInt16(CBaseObject* pcThis, uint16* pai, size uiLength, const char* szFieldName);
	void					UnmanagedUInt32(CBaseObject* pcThis, uint32* pi, const char* szFieldName);
	void					UnmanagedUInt32(CBaseObject* pcThis, uint32* pai, size uiLength, const char* szFieldName);
	void					UnmanagedUInt64(CBaseObject* pcThis, uint64* pi, const char* szFieldName);
	void					UnmanagedUInt64(CBaseObject* pcThis, uint64* pai, size uiLength, const char* szFieldName);
	void					UnmanagedSUInt(CBaseObject* pcThis, uint* pi, const char* szFieldName);
	void					UnmanagedSUInt(CBaseObject* pcThis, uint* pai, size uiLength, const char* szFieldName);
	void					UnmanagedSize(CBaseObject* pcThis, size* pi, const char* szFieldName);
	void					UnmanagedSize(CBaseObject* pcThis, size* pai, size uiLength, const char* szFieldName);
	void					UnmanagedLSize(CBaseObject* pcThis, lsize* pi, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float32* pf, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float32* paf, size uiLength, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float64* pf, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float64* paf, size uiLength, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float128* pf, const char* szFieldName);
	void					UnmanagedFloat(CBaseObject* pcThis, float128* paf, size uiLength, const char* szFieldName);
	void					UnmanagedChar(CBaseObject* pcThis, char8* pc, const char* szFieldName);
	void					UnmanagedChar(CBaseObject* pcThis, char8* pac, size uiLength, const char* szFieldName);
	void					UnmanagedChar(CBaseObject* pcThis, char16* pc, const char* szFieldName);
	void					UnmanagedChar(CBaseObject* pcThis, char16* pac, size uiLength, const char* szFieldName);
	void					UnmanagedBool(CBaseObject* pcThis, bool* pb, const char* szFieldName);
	void					UnmanagedBool(CBaseObject* pcThis, bool* pab, size uiLength, const char* szFieldName);

	void					UnmanagedEnum(CBaseObject* pcThis, void* pe, size uiSizeof, bool bSigned, const char* szFieldName);
	void					UnmanagedEnumSize(CBaseObject* pcThis, size* pe, const char* szFieldName);

	void					UnmanagedString(CBaseObject* pcThis, CChars* pcChars, const char* szFieldName);
	void					UnmanagedString(CBaseObject* pcThis, CCharsImmutable* pcChars, const char* szFieldName);
	void					UnmanagedNumber(CBaseObject* pcThis, CNumber* pcNumber, const char* szFieldName);
	void					UnmanagedDate(CBaseObject* pcThis, CDate* pcDate, const char* szFieldName);

	void					UnmanagedData(CBaseObject* pcThis, void* pv, size uiSizeof, size uiFileSize, size uiNumSizes, const char* szFieldName);
	void					UnmanagedUnknown(CBaseObject* pcThis, void* pv, size uiSizeof, const char* szFieldName);
	void					UnmanagedPointer(CBaseObject* pcThis, void** pv, const char* szFieldName);

	void					Unmanaged2Float(CBaseObject* pcThis, SFloat32Vec2* pf, const char* szFieldName);
	void					Unmanaged2Float(CBaseObject* pcThis, SFloat32Vec2* pf, size uiLength, const char* szFieldName);
	void					Unmanaged3Float(CBaseObject* pcThis, SFloat32Vec3* pf, const char* szFieldName);
	void					Unmanaged3Float(CBaseObject* pcThis, SFloat32Vec3* pf, size uiLength, const char* szFieldName);
	void					Unmanaged4Float(CBaseObject* pcThis, SFloat32Vec4* pf, const char* szFieldName);
	void					Unmanaged4Float(CBaseObject* pcThis, SFloat32Vec4* pf, size uiLength, const char* szFieldName);
	void					Unmanaged4x4Float(CBaseObject* pcThis, SFloat4x4* pf, const char* szFieldName);
	void					Unmanaged4x4Float(CBaseObject* pcThis, SFloat4x4* pf, size uiLength, const char* szFieldName);

	void					Unmanaged2Int(CBaseObject* pcThis, SInt32Vec2* pf, const char* szFieldName);
	void					Unmanaged2Int(CBaseObject* pcThis, SInt32Vec2* pf, size uiLength, const char* szFieldName);
	void					Unmanaged3Int(CBaseObject* pcThis, SInt32Vec3* pf, const char* szFieldName);
	void					Unmanaged3Int(CBaseObject* pcThis, SInt32Vec3* pf, size uiLength, const char* szFieldName);
	void					Unmanaged4Int(CBaseObject* pcThis, SInt32Vec4* pf, const char* szFieldName);
	void					Unmanaged4Int(CBaseObject* pcThis, SInt32Vec4* pf, size uiLength, const char* szFieldName);

protected:
	bool					FieldOffset(CBaseObject* pcThis, void* pvField, const char* szFieldName, ptrdiff_t* piOffset);
	CField*					AddField(size uiFieldSize, const char* szName);
	const char*				DeclaringNow(void);
	template<class TField>
	TField*					NewField(CArrayVoidPtr* papcFields, const char* szName);
	void					Unmanaged(CBaseObject* pcThis, EPrimitiveType eType, void* pv, const char* szFieldName);
	void					Unmanaged(CBaseObject* pcThis, EPrimitiveType eType, void* pv, size uiLength, const char* szFieldName);
	//noinspection LongParameterList: a field in memory and on disk, given by this class's own functions only.
	void					Unmanaged(CBaseObject* pcThis, EPrimitiveType eDiskType, EUnmanagedDisk eDisk, void* pv, size uiElementSize, size uiDiskElementSize, size uiLength, const char* szFieldName);
};


#endif // __CLASS_H__

