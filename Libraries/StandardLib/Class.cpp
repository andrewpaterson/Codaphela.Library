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
#include "BaseLib/StringHelper.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "PrimitiveObject.h"
#include "BaseObject.h"
#include "Classes.h"
#include "Class.h"


//////////////////////////////////////////////////////////////////////////
//
// Where pvField is in pcThis.  A field before the object (a negative
// offset) isn't one of its fields: that's an error and no field is added.
//
//////////////////////////////////////////////////////////////////////////
bool CClass::FieldOffset(CBaseObject* pcThis, void* pvField, const char* szFieldName, ptrdiff_t* piOffset)
{
	*piOffset = (ptrdiff_t)((ptr)pvField - (ptr)pcThis);
	if (*piOffset < 0)
	{
		return gcLogger.Error2(__METHOD__, " Field [", szFieldName, "] of class [", GetName(), "] isn't inside the object.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A new field (constructed, not Init'd) at the end of the class's fields,
// named szName, and listed in papcFields with the others of its kind.
//
//////////////////////////////////////////////////////////////////////////
template<class TField>
TField* CClass::NewField(CArrayVoidPtr* papcFields, const char* szName)
{
	TField*	pcField;

	pcField = (TField*)AddField(sizeof(TField), szName);
	PostMalloc<TField>(pcField);
	pcField->SetDeclaringClass(DeclaringNow());
	papcFields->Add(pcField);
	return pcField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Init(const char* szClassName, size uiSize, EPrimitiveType eType, CClasses* pcClasses)
{
	mszClassName.Init(szClassName);
	mpcClassesThisIn = pcClasses;

	muiSize = uiSize;
	meType = eType;
	muiFlags = 0;

	macFields.Init();

	mapcPointers.Init();
	mapcWeakPointers.Init();
	mapcEmbeddedObjects.Init();
	mapcPrimitives.Init();
	mapcUnmanaged.Init();

	mszDeclaring = NULL;
	mapszDeclaring.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Kill(void)
{
	size		i;
	CField*		pcField;
	size		uiFields;

	mapszDeclaring.Kill();
	mszDeclaring = NULL;

	mapcUnmanaged.Kill();
	mapcPrimitives.Kill();
	mapcEmbeddedObjects.Kill();
	mapcWeakPointers.Kill();
	mapcPointers.Kill();

	uiFields = macFields.NumElements();
	for (i = 0; i < uiFields; i++)
	{
		pcField = (CField*)macFields.Get(i);
		pcField->Kill();
	}
	macFields.Kill();

	muiFlags = 0;
	muiSize = 0;
	meType = PT_Undefined;

	mszClassName.Kill();
	mpcClassesThisIn = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::DeclaredBy(const char* szClassName)
{
	size	i;

	if ((mszDeclaring != NULL) && (StringCompare(mszDeclaring, szClassName) == 0))
	{
		return;
	}
	mszDeclaring = szClassName;
	for (i = 0; i < mapszDeclaring.NumElements(); i++)
	{
		if (StringCompare((const char*)mapszDeclaring.GetPtr(i), szClassName) == 0)
		{
			return;
		}
	}
	mapszDeclaring.Add((void*)szClassName);
}


//////////////////////////////////////////////////////////////////////////
//
// The class a field made now is declared by: the last DeclaredBy, or the
// class itself for a field made without one (a primitive class's value).
//
//////////////////////////////////////////////////////////////////////////
const char* CClass::DeclaringNow(void)
{
	if (mszDeclaring != NULL)
	{
		return mszDeclaring;
	}
	return mszClassName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the classes it derives from declare a field of it, or say
// they are its bases with M_Class().  A base whose Class() does neither,
// or that has no Class() of its own, isn't seen.
//
//////////////////////////////////////////////////////////////////////////
size CClass::NumBases(void)
{
	size	i;
	size	uiBases;

	uiBases = 0;
	for (i = 0; i < mapszDeclaring.NumElements(); i++)
	{
		if (!mszClassName.Equals((const char*)mapszDeclaring.GetPtr(i)))
		{
			uiBases++;
		}
	}
	return uiBases;
}


//////////////////////////////////////////////////////////////////////////
//
// The bases that declare its fields or call M_Class(), the nearest
// first: 0 is the class it derives from.
//
//////////////////////////////////////////////////////////////////////////
const char* CClass::GetBase(size uiIndex)
{
	size		i;
	const char*	szClassName;

	for (i = mapszDeclaring.NumElements(); i > 0; i--)
	{
		szClassName = (const char*)mapszDeclaring.GetPtr(i - 1);
		if (!mszClassName.Equals(szClassName))
		{
			if (uiIndex == 0)
			{
				return szClassName;
			}
			uiIndex--;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Complete(void)
{
	muiFlags |= CLASS_FLAGS_COMPLETE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Primitive(void)
{
	muiFlags |= CLASS_FLAGS_PRIMITIVE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Unmanaged(void)
{
	muiFlags |= CLASS_FLAGS_UNMANAGED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Nes(void)
{
	muiFlags |= CLASS_FLAGS_HAS_NES;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::System(void)
{
	muiFlags |= CLASS_FLAGS_SYSTEM;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::IsComplete(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_COMPLETE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::IsUnmanaged(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_UNMANAGED);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::IsPrimitive(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_PRIMITIVE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::HasNes(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_HAS_NES);
}


//////////////////////////////////////////////////////////////////////////
//
// The class's objects exist only while the program runs (a cache, a
// helper made again when it is needed).  Set from the class's Class().
//
//////////////////////////////////////////////////////////////////////////
void CClass::Transient(void)
{
	muiFlags |= CLASS_FLAGS_TRANSIENT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::IsTransient(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_TRANSIENT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Deprecated(void)
{
	muiFlags |= CLASS_FLAGS_DEPRECATED;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClass::IsDeprecated(void) const
{
	return FixBool(muiFlags & CLASS_FLAGS_DEPRECATED);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CField* CClass::GetField(const char* szFieldName)
{
	CField*		pcField;

	if (StrEmpty(szFieldName))
	{
		return NULL;
	}

	pcField = (CField*)macFields.GetHead();
	while (pcField)
	{
		if (StringCompare(pcField->GetName(), szFieldName) == 0)
		{
			return pcField;
		}
		pcField = (CField*)macFields.GetNext(pcField);
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointerField* CClass::Pointer(CBaseObject* pcThis, CPointer* ppPointer, const char* szFieldName)
{
	CPointerField*	pcPointerField;
	ptrdiff_t		iOffset;

	if (!FieldOffset(pcThis, ppPointer, szFieldName, &iOffset))
	{
		return NULL;
	}
	pcPointerField = NewField<CPointerField>(&mapcPointers, szFieldName);
	pcPointerField->Init(iOffset, this, szFieldName);
	return pcPointerField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWeakPointerField* CClass::WeakPointer(CBaseObject* pcThis, CWeakPointer* pcPointer, const char* szFieldName)
{
	CWeakPointerField*	pcWeakPointerField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pcPointer, szFieldName, &iOffset))
	{
		return NULL;
	}
	pcWeakPointerField = NewField<CWeakPointerField>(&mapcWeakPointers, szFieldName);
	pcWeakPointerField->Init(iOffset, this, szFieldName);
	return pcWeakPointerField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, CPrimitiveObject* pcPrimitive, void* pvPrimitive, const char* szFieldName)
{
	CPrimitiveField*	pcDataField;
	ptrdiff_t			iObjectOffset;
	ptrdiff_t			iValueOffset;
	CClass*				pcClass;
	SDataIO*			psIO;

	if (!FieldOffset(pcThis, pcPrimitive, szFieldName, &iObjectOffset) || !FieldOffset(pcThis, pvPrimitive, szFieldName, &iValueOffset))
	{
		return NULL;
	}
	pcPrimitive->SetEmbedding((CObject*)pcThis);

	pcDataField = AddPrimitive(szFieldName);
	pcClass = GetClass(pcPrimitive->GetClassType());
	psIO = gcDataTypesIO.GetIO(pcClass->GetName());
	pcDataField->Init(pcClass, iObjectOffset, iValueOffset, this, psIO, szFieldName);
	return pcDataField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObjectField* CClass::Embedded(CBaseObject* pcThis, CBaseObject* pcObject, const char* szFieldName)
{
	CEmbeddedObjectField*	pcEmbeddedObjectField;
	ptrdiff_t				iOffset;

	if (!FieldOffset(pcThis, pcObject, szFieldName, &iOffset))
	{
		return NULL;
	}
	pcEmbeddedObjectField = NewField<CEmbeddedObjectField>(&mapcEmbeddedObjects, szFieldName);
	pcEmbeddedObjectField->Init(pcObject->GetClass(), iOffset, this, szFieldName);
	return pcEmbeddedObjectField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Int8* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, UInt8* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Int16* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, UInt16* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Int32* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, UInt32* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Int64* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, UInt64* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Bool* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Float32* pcPrimitive, const char* szFieldName)	{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Float64* pcPrimitive, const char* szFieldName)	{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Char8* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }
CPrimitiveField* CClass::Primitive(CBaseObject* pcThis, Char16* pcPrimitive, const char* szFieldName)		{ return Primitive(pcThis, pcPrimitive, pcPrimitive->GetPrimitivePointer(), szFieldName); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedInt8(CBaseObject* pcThis, int8* pc, const char* szFieldName)						{ Unmanaged(pcThis, PT_int8, pc, szFieldName); }
void CClass::UnmanagedInt8(CBaseObject* pcThis, int8* pac, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_int8, pac, uiLength, szFieldName); }
void CClass::UnmanagedInt16(CBaseObject* pcThis, int16* pc, const char* szFieldName)						{ Unmanaged(pcThis, PT_int16, pc, szFieldName); }
void CClass::UnmanagedInt16(CBaseObject* pcThis, int16* pac, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_int16, pac, uiLength, szFieldName); }
void CClass::UnmanagedInt32(CBaseObject* pcThis, int32* pi, const char* szFieldName)						{ Unmanaged(pcThis, PT_int32, pi, szFieldName); }
void CClass::UnmanagedInt32(CBaseObject* pcThis, int32* pai, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_int32, pai, uiLength, szFieldName); }
void CClass::UnmanagedInt64(CBaseObject* pcThis, int64* pi, const char* szFieldName)						{ Unmanaged(pcThis, PT_int64, pi, szFieldName); }
void CClass::UnmanagedInt64(CBaseObject* pcThis, int64* pai, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_int64, pai, uiLength, szFieldName); }
void CClass::UnmanagedSInt(CBaseObject* pcThis, int* pi, const char* szFieldName)							{ Unmanaged(pcThis, PT_int32, UD_Signed, pi, sizeof(int), sizeof(int32), 1, szFieldName); }
void CClass::UnmanagedSInt(CBaseObject* pcThis, int* pai, size uiLength, const char* szFieldName)			{ Unmanaged(pcThis, PT_int32, UD_Signed, pai, sizeof(int), sizeof(int32), uiLength, szFieldName); }
void CClass::UnmanagedUInt8(CBaseObject* pcThis, uint8* pc, const char* szFieldName)						{ Unmanaged(pcThis, PT_uint8, pc, szFieldName); }
void CClass::UnmanagedUInt8(CBaseObject* pcThis, uint8* pac, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_uint8, pac, uiLength, szFieldName); }
void CClass::UnmanagedUInt16(CBaseObject* pcThis, uint16* pc, const char* szFieldName)					{ Unmanaged(pcThis, PT_uint16, pc, szFieldName); }
void CClass::UnmanagedUInt16(CBaseObject* pcThis, uint16* pac, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_uint16, pac, uiLength, szFieldName); }
void CClass::UnmanagedUInt32(CBaseObject* pcThis, uint32* pi, const char* szFieldName)					{ Unmanaged(pcThis, PT_uint32, pi, szFieldName); }
void CClass::UnmanagedUInt32(CBaseObject* pcThis, uint32* pai, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_uint32, pai, uiLength, szFieldName); }
void CClass::UnmanagedUInt64(CBaseObject* pcThis, uint64* pi, const char* szFieldName)					{ Unmanaged(pcThis, PT_uint64, pi, szFieldName); }
void CClass::UnmanagedUInt64(CBaseObject* pcThis, uint64* pai, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_uint64, pai, uiLength, szFieldName); }
void CClass::UnmanagedSUInt(CBaseObject* pcThis, uint* pi, const char* szFieldName)						{ Unmanaged(pcThis, PT_uint32, UD_Unsigned, pi, sizeof(uint), sizeof(uint32), 1, szFieldName); }
void CClass::UnmanagedSUInt(CBaseObject* pcThis, uint* pai, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_uint32, UD_Unsigned, pai, sizeof(uint), sizeof(uint32), uiLength, szFieldName); }
void CClass::UnmanagedSize(CBaseObject* pcThis, size* pi, const char* szFieldName)						{ Unmanaged(pcThis, PT_uint64, UD_Size, pi, sizeof(size), sizeof(uint64), 1, szFieldName); }
void CClass::UnmanagedSize(CBaseObject* pcThis, size* pai, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_uint64, UD_Size, pai, sizeof(size), sizeof(uint64), uiLength, szFieldName); }
void CClass::UnmanagedLSize(CBaseObject* pcThis, lsize* pi, const char* szFieldName)						{ Unmanaged(pcThis, PT_uint64, UD_Size, pi, sizeof(lsize), sizeof(uint64), 1, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float32* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_float32, pf, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float32* paf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_float32, paf, uiLength, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float64* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_float64, pf, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float64* paf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_float64, paf, uiLength, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float128* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_float96, UD_Unchecked, pf, sizeof(float128), sizeof(float128), 1, szFieldName); }
void CClass::UnmanagedFloat(CBaseObject* pcThis, float128* paf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_float96, UD_Unchecked, paf, sizeof(float128), sizeof(float128), uiLength, szFieldName); }
void CClass::UnmanagedChar(CBaseObject* pcThis, char8* pc, const char* szFieldName)						{ Unmanaged(pcThis, PT_char8, pc, szFieldName); }
void CClass::UnmanagedChar(CBaseObject* pcThis, char8* pac, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_char8, pac, uiLength, szFieldName); }
void CClass::UnmanagedChar(CBaseObject* pcThis, char16* pc, const char* szFieldName)						{ Unmanaged(pcThis, PT_char16, pc, szFieldName); }
void CClass::UnmanagedChar(CBaseObject* pcThis, char16* pac, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_char16, pac, uiLength, szFieldName); }
void CClass::UnmanagedBool(CBaseObject* pcThis, bool* pb, const char* szFieldName)						{ Unmanaged(pcThis, PT_bool, pb, szFieldName); }
void CClass::UnmanagedBool(CBaseObject* pcThis, bool* pab, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_bool, pab, uiLength, szFieldName); }


void CClass::UnmanagedString(CBaseObject* pcThis, CChars* pcChars, const char* szFieldName)				{ Unmanaged(pcThis, PT_String, pcChars, szFieldName); }
void CClass::UnmanagedString(CBaseObject* pcThis, CCharsImmutable* pcChars, const char* szFieldName)		{ Unmanaged(pcThis, PT_StringImmutable, pcChars, szFieldName); }
void CClass::UnmanagedNumber(CBaseObject* pcThis, CNumber* pcNumber, const char* szFieldName)				{ Unmanaged(pcThis, PT_Number, pcNumber, szFieldName); }
void CClass::UnmanagedDate(CBaseObject* pcThis, CDate* pcDate, const char* szFieldName)					{ Unmanaged(pcThis, PT_Date, pcDate, szFieldName); }

void CClass::Unmanaged2Float(CBaseObject* pcThis, SFloat32Vec2* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_M2float32, pf, szFieldName); }
void CClass::Unmanaged2Float(CBaseObject* pcThis, SFloat32Vec2* pf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_M2float32, pf, uiLength, szFieldName); }
void CClass::Unmanaged3Float(CBaseObject* pcThis, SFloat32Vec3* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_M3float32, pf, szFieldName); }
void CClass::Unmanaged3Float(CBaseObject* pcThis, SFloat32Vec3* pf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_M3float32, pf, uiLength, szFieldName); }
void CClass::Unmanaged4Float(CBaseObject* pcThis, SFloat32Vec4* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_M4float32, pf, szFieldName); }
void CClass::Unmanaged4Float(CBaseObject* pcThis, SFloat32Vec4* pf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_M4float32, pf, uiLength, szFieldName); }
void CClass::Unmanaged4x4Float(CBaseObject* pcThis, SFloat4x4* pf, const char* szFieldName)					{ Unmanaged(pcThis, PT_M4x4float32, pf, szFieldName); }
void CClass::Unmanaged4x4Float(CBaseObject* pcThis, SFloat4x4* pf, size uiLength, const char* szFieldName)	{ Unmanaged(pcThis, PT_M4x4float32, pf, uiLength, szFieldName); }

void CClass::Unmanaged2Int(CBaseObject* pcThis, SInt32Vec2* pf, const char* szFieldName)						{ Unmanaged(pcThis, PT_M2int32, pf, szFieldName); }
void CClass::Unmanaged2Int(CBaseObject* pcThis, SInt32Vec2* pf, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_M2int32, pf, uiLength, szFieldName); }
void CClass::Unmanaged3Int(CBaseObject* pcThis, SInt32Vec3* pf, const char* szFieldName)						{ Unmanaged(pcThis, PT_M3int32, pf, szFieldName); }
void CClass::Unmanaged3Int(CBaseObject* pcThis, SInt32Vec3* pf, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_M3int32, pf, uiLength, szFieldName); }
void CClass::Unmanaged4Int(CBaseObject* pcThis, SInt32Vec4* pf, const char* szFieldName)						{ Unmanaged(pcThis, PT_M4int32, pf, szFieldName); }
void CClass::Unmanaged4Int(CBaseObject* pcThis, SInt32Vec4* pf, size uiLength, const char* szFieldName)		{ Unmanaged(pcThis, PT_M4int32, pf, uiLength, szFieldName); }


//////////////////////////////////////////////////////////////////////////
//
// An enum field is as large as the enum is in the object (uiSizeof, an
// int's unless the enum says otherwise), not as PT_Enum's own size, which
// is that of an enum written with its type: saved and loaded by that
// size it would read and write past the field.
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedEnum(CBaseObject* pcThis, void* pe, size uiSizeof, bool bSigned, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pe, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	if ((uiSizeof == sizeof(int8)) || (uiSizeof == sizeof(int64)))
	{
		//A stated width of a byte keeps it; eight bytes are eight on every build.
		pcUnmanagedField->Init(PT_Enum, iOffset, this, uiSizeof, 1, szFieldName);
	}
	else if ((uiSizeof == sizeof(int)) || (uiSizeof == sizeof(int32)))
	{
		//A plain enum is an int, where an int holds its values: four bytes on disk whatever an int is here.
		pcUnmanagedField->Init(PT_Enum, bSigned ? UD_Signed : UD_Unsigned, iOffset, this, uiSizeof, sizeof(int32), 1, szFieldName);
	}
	else
	{
		//A stated width of two bytes, in a build whose int is four: where an int is two bytes it couldn't be told from a
		//plain enum, so it has no one size on disk.
		gcLogger.Error2(__METHOD__, " The enum field [", szFieldName, "] of class [", GetName(), "] is [", SizeToString(uiSizeof), "] bytes: an enum that is saved is a byte, or a plain enum.", NULL);
		pcUnmanagedField->Init(PT_Enum, iOffset, this, uiSizeof, 1, szFieldName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A size whose values have names: an enum of a size's width on disk,
// eight bytes, where all ones (MAX_SIZE, no value) is all ones too.
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedEnumSize(CBaseObject* pcThis, size* pe, const char* szFieldName)
{
	Unmanaged(pcThis, PT_Enum, UD_Size, pe, sizeof(size), sizeof(uint64), 1, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
// A struct, with what SDataOnDisk says of its type: the bytes of one in a
// file and how many sizes it is made of, or 0 bytes if nothing says it is
// the same on every build.  That is no fault in a class that isn't saved.
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedData(CBaseObject* pcThis, void* pv, size uiSizeof, size uiFileSize, size uiNumSizes, const char* szFieldName)
{
	EUnmanagedDisk	eDisk;

	eDisk = UD_AsMemory;
	if (uiFileSize == 0)
	{
		eDisk = UD_Unchecked;
		uiFileSize = uiSizeof;
	}
	else if (uiNumSizes != 0)
	{
		eDisk = UD_Sizes;
	}
	Unmanaged(pcThis, PT_Data, eDisk, pv, uiSizeof, uiFileSize, 1, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedUnknown(CBaseObject* pcThis, void* pv, size uiSizeof, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pv, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	pcUnmanagedField->Init(PT_Undefined, iOffset, this, 0, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::UnmanagedPointer(CBaseObject* pcThis, void** pv, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pv, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	pcUnmanagedField->Init(PT_Pointer, iOffset, this, 1, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Unmanaged(CBaseObject* pcThis, EPrimitiveType eType, void* pv, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pv, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	pcUnmanagedField->Init(eType, iOffset, this, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClass::Unmanaged(CBaseObject* pcThis, EPrimitiveType eType, void* pv, size uiLength, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pv, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	pcUnmanagedField->Init(eType, iOffset, this, uiLength, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
// A field whose size in memory depends on the build (an int, a size): it
// is written as uiDiskElementSize bytes of eDiskType on every build.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each finds its field's offset and adds it, and differs in the Init it calls.
void CClass::Unmanaged(CBaseObject* pcThis, EPrimitiveType eDiskType, EUnmanagedDisk eDisk, void* pv, size uiElementSize, size uiDiskElementSize, size uiLength, const char* szFieldName)
{
	CUnmanagedField*	pcUnmanagedField;
	ptrdiff_t			iOffset;

	if (!FieldOffset(pcThis, pv, szFieldName, &iOffset))
	{
		return;
	}
	pcUnmanagedField = AddUnmanaged(szFieldName);
	pcUnmanagedField->Init(eDiskType, eDisk, iOffset, this, uiElementSize, uiDiskElementSize, uiLength, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClasses* CClass::GetClasses(void) const
{
	return mpcClassesThisIn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClass::GetName(void) const
{
	return mszClassName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPrimitiveType CClass::GetType(void) const
{
	return meType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CClass::GetSizeOf(void) const
{
	return muiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClass::GetClass(EPrimitiveType eType)
{
	return mpcClassesThisIn->Get(eType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CField* CClass::AddField(size uiFieldSize, const char* szName)
{
	size	uiNameLength;
	CField*	pcField;

	uiNameLength = StrLen(szName) + 1;
	pcField = (CField*)macFields.Add(uiFieldSize + uiNameLength);
	return pcField;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnmanagedField* CClass::AddUnmanaged(const char* szFieldName)
{
	return NewField<CUnmanagedField>(&mapcUnmanaged, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrimitiveField* CClass::AddPrimitive(const char* szFieldName)
{
	return NewField<CPrimitiveField>(&mapcPrimitives, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayVoidPtr* CClass::GetPointerFields(void)
{
	return &mapcPointers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayVoidPtr* CClass::GetWeakPointerFields(void)
{
	return &mapcWeakPointers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayVoidPtr* CClass::GetEmbeddedObjectFields(void)
{
	return &mapcEmbeddedObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayVoidPtr* CClass::GetPrimitiveFields(void)
{
	return &mapcPrimitives;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayVoidPtr* CClass::GetUnmanagedFields(void)
{
	return &mapcUnmanaged;
}

