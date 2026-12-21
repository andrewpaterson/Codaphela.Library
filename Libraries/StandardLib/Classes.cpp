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
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "Array.h"
#include "Set.h"
#include "Root.h"
#include "ArrayObject.h"
#include "IndexObject.h"
#include "MapObject.h"
#include "String.h"
#include "PointerContainer.h"
#include "HollowObject.h"
#include "FreeObjects.h"
#include "Integer.h"
#include "Float.h"
#include "Character.h"
#include "PrimitiveVoid.h"
#include "Classes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClasses::Init(CObjects* pcObjects)
{
	DataIOValidate();
	TypesValidate();

	muiCurrentClassType = 0;
	mpcPointer = NULL;

	maClasses.Init(sizeof(CClass));
	mmcpClassesByName.Init();
	mmcpClassesByType.Init();

	mcUnmanaged.Init(this);

	mmiBuiltInTypes.Init();
	AddBuiltInTypes();
	muiCurrentClassType = FIRST_PROGRAM_CLASS_TYPE - 1;

	AddSystemClasses();
	mcPrimitive.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClasses::Kill(void)
{
	SFreeListIterator	sIter;
	CClass*				pcClass;

	mcUnmanaged.Kill();

	mmcpClassesByName.Kill();
	mmcpClassesByType.Kill();
	mmiBuiltInTypes.Kill();

	pcClass = (CClass*)maClasses.StartIteration(&sIter);
	while (pcClass)
	{
		pcClass->Kill();
		pcClass = (CClass*)maClasses.Iterate(&sIter);
	}
	maClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClasses::AddSystemClasses(void)
{
	mpcPointer = Add("Pointer", sizeof(CPointer), (EPrimitiveType)BCT_Pointer);
	mpcPointer->System();
	mpcPointer->Complete();

	AddSystemClassAndConstructor<CSetObject>();
	AddSystemClassAndConstructor<CSet<>>();
	AddSystemClassAndConstructor<CArrayObject>();
	AddSystemClassAndConstructor<CArray<>>();
	AddSystemClassAndConstructor<CRoot>();
	AddSystemClassAndConstructor<CString>();
	AddSystemClassAndConstructor<CPointerContainer>();
	AddSystemClassAndConstructor<CIndexObject>();
	AddSystemClassAndConstructor<CMapObject>();
	AddSystemClassAndConstructor<CFreeObjects>();

	AddConstructor<CHollowObject>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::Add(const char* szClassName, size uiSize, EPrimitiveType eType)
{
	CClass* pcClass;

	pcClass = (CClass*)maClasses.Add();
	pcClass->Init(szClassName, uiSize, eType, this);
	mmcpClassesByName.Put(szClassName, &pcClass);
	mmcpClassesByType.Put(eType, &pcClass);

	return pcClass;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::Add(const char* szClassName, size uiSize)
{
	int32	iBuiltIn;

	iBuiltIn = mmiBuiltInTypes.Get(szClassName, -1);
	if (iBuiltIn >= 0)
	{
		return Add(szClassName, uiSize, (EPrimitiveType)iBuiltIn);
	}
	return Add(szClassName, uiSize, (EPrimitiveType)GetNextClassType());
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::Get(const char* szClassName)
{
	CClass** ppcClass;

	ppcClass = mmcpClassesByName.Get(szClassName);
	if (ppcClass)
	{
		return *ppcClass;
	}
	return NULL;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::Get(EPrimitiveType eType)
{
	CClass** ppcClass;

	ppcClass = mmcpClassesByType.Get(eType);
	if (ppcClass)
	{
		return *ppcClass;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::GetValid(EPrimitiveType eType)
{
	CClass** ppcClass;

	ppcClass = mmcpClassesByType.Get(eType);
	if (ppcClass)
	{
		return *ppcClass;
	}
	ValidateType(eType);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::Get(uint32 uiType)
{
	return Get((EPrimitiveType)uiType);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnmanagedClasses* CClasses::GetUnmanagedClasses(void)
{
	return &mcUnmanaged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrimitiveClasses* CClasses::GetPrimitiveClasses(void)
{
	return &mcPrimitive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CClasses::GetPointer(void) const
{
	return mpcPointer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClasses::AddBuiltInTypes(void)
{
	mmiBuiltInTypes.Put("Pointer", BCT_Pointer);
	mmiBuiltInTypes.Put(CSetObject::StaticClassName(), BCT_SetObject);
	mmiBuiltInTypes.Put(CSet<>::StaticClassName(), BCT_Set);
	mmiBuiltInTypes.Put(CArrayObject::StaticClassName(), BCT_ArrayObject);
	mmiBuiltInTypes.Put(CArray<>::StaticClassName(), BCT_Array);
	mmiBuiltInTypes.Put(CRoot::StaticClassName(), BCT_Root);
	mmiBuiltInTypes.Put(CString::StaticClassName(), BCT_String);
	mmiBuiltInTypes.Put(CPointerContainer::StaticClassName(), BCT_PointerContainer);
	mmiBuiltInTypes.Put(CIndexObject::StaticClassName(), BCT_IndexObject);
	mmiBuiltInTypes.Put(CMapObject::StaticClassName(), BCT_MapObject);
	mmiBuiltInTypes.Put(CFreeObjects::StaticClassName(), BCT_FreeObjects);
	mmiBuiltInTypes.Put(Int8::StaticClassName(), BCT_Int8);
	mmiBuiltInTypes.Put(Int16::StaticClassName(), BCT_Int16);
	mmiBuiltInTypes.Put(Int32::StaticClassName(), BCT_Int32);
	mmiBuiltInTypes.Put(Int64::StaticClassName(), BCT_Int64);
	mmiBuiltInTypes.Put(UInt8::StaticClassName(), BCT_UInt8);
	mmiBuiltInTypes.Put(UInt16::StaticClassName(), BCT_UInt16);
	mmiBuiltInTypes.Put(UInt32::StaticClassName(), BCT_UInt32);
	mmiBuiltInTypes.Put(UInt64::StaticClassName(), BCT_UInt64);
	mmiBuiltInTypes.Put(Float32::StaticClassName(), BCT_Float32);
	mmiBuiltInTypes.Put(Float64::StaticClassName(), BCT_Float64);
	mmiBuiltInTypes.Put(Bool::StaticClassName(), BCT_Bool);
	mmiBuiltInTypes.Put(Char8::StaticClassName(), BCT_Char8);
	mmiBuiltInTypes.Put(Char16::StaticClassName(), BCT_Char16);
	mmiBuiltInTypes.Put(Void::StaticClassName(), BCT_Void);
	mmiBuiltInTypes.Put(CHollowObject::StaticClassName(), BCT_HollowObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CClasses::GetNextClassType(void)
{
	muiCurrentClassType++;
	return muiCurrentClassType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClasses::ValidateType(EPrimitiveType eType)
{
	const char* szName;

	if (eType < NUM_PRIMITIVE_TYPES)
	{
		if (gbTypeNames)
		{
			szName = gcTypeNames.GetPrettyName(eType);
			if (!szName)
			{
				szName = "";
			}
			gcLogger.Error2(__METHOD__, " Classes does not contain unmanaged primitive class with ID [", IntToString(eType), "] and name [", szName, "].  Check CUnmanagedClasses is initialised.", NULL);
		}
		else
		{
			gcLogger.Error2(__METHOD__, " Classes does not contain unmanaged primitive class with ID [", IntToString(eType), "].  Check CUnmanagedClasses is initialised.", NULL);
		}
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Classes does not contain class with ID [", IntToString(eType), "].", NULL);
	}
	return;
}

