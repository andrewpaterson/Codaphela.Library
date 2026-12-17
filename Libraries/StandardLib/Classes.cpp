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

	muiCurrentClassType = CLASS_TYPES - 1;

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
	mpcPointer = Add("Pointer", sizeof(CPointer));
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

