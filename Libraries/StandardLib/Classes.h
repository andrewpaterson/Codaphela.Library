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
#ifndef __CLASSES_H__
#define __CLASSES_H__
#include "BaseLib/MapStringTemplate.h"
#include "BaseLib/MapIntTemplate.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/FreeList.h"
#include "UnmanagedClasses.h"
#include "PrimitiveClasses.h"
#include "Class.h"
#include "BaseLib/GlobalDataTypesIO.h"


//The type numbers of the classes the object system has itself, the same in every program and every store: a record
//holds its class's number, and these classes are registered before any store's schema can be read to number them.  Only ever added to at the
//end, never renumbered; at most 0x80 of them, below FIRST_PROGRAM_CLASS_TYPE.
enum EBuiltInClassType
{
	BCT_Pointer = CLASS_TYPES,
	BCT_SetObject,
	BCT_Set,
	BCT_ArrayObject,
	BCT_Array,
	BCT_Root,
	BCT_String,
	BCT_PointerContainer,
	BCT_IndexObject,
	BCT_MapObject,
	BCT_FreeObjects,
	BCT_Int8,
	BCT_Int16,
	BCT_Int32,
	BCT_Int64,
	BCT_UInt8,
	BCT_UInt16,
	BCT_UInt32,
	BCT_UInt64,
	BCT_Float32,
	BCT_Float64,
	BCT_Bool,
	BCT_Char8,
	BCT_Char16,
	BCT_Void,
	BCT_HollowObject,
	BCT_ObjectSchema,  //A store's schema object's record (ObjectSchema.h): no class is registered for it.

	BCT_End
};

//A program's classes are numbered from here, in the order they're registered, or by the store's schema.
#define FIRST_PROGRAM_CLASS_TYPE	0x100

#if BCT_End > FIRST_PROGRAM_CLASS_TYPE
#error "Too many built-in classes: they're numbered below FIRST_PROGRAM_CLASS_TYPE."
#endif


typedef CMapStringTemplate<CClass*> CMapClassesByName;
typedef CHashMapString<int32> CMapBuiltInTypes;
typedef CMapIntTemplate<CClass*>	CMapClassesByType;


class CObjects;
class CClasses
{
protected:
	CMapClassesByName	mmcpClassesByName;
	CMapClassesByType	mmcpClassesByType;
	CMapBuiltInTypes	mcBuiltInTypes;  //Each built-in class's EBuiltInClassType, by its name.
	CFreeList			maClasses;

	CUnmanagedClasses	mcUnmanaged;
	CPrimitiveClasses	mcPrimitive;

	uint32				muiCurrentClassType;

	CClass*				mpcPointer;
	CObjects*			mpcObjects;  //Whose store's schema numbers a program's classes; NULL numbers them in turn from FIRST_PROGRAM_CLASS_TYPE.

public:
	void				Init(CObjects* pcObjects);
	void				Kill(void);
	void				AddSystemClasses(void);

	CClass*				Get(const char* szClassName);
	CClass*				Get(EPrimitiveType eType);
	CClass*				Get(uint32 uiType);

	CClass*				GetValid(EPrimitiveType eType);

	CClass*				Add(const char* szClassName, size uiSize, EPrimitiveType eType);
	CClass*				Add(const char* szClassName, size uiSize);

	CClass*				GetPointer(void) const;

	CUnmanagedClasses*	GetUnmanagedClasses(void);
	CPrimitiveClasses*	GetPrimitiveClasses(void);

	void				ValidateType(EPrimitiveType eType);
	template<class M>
	void				AddConstructorAndIO(void);
	template<class M>
	void				AddSystemClassAndConstructor(void);
	template<class M>
	void				AddConstructor(void);

protected:
	void				AddBuiltInTypes(void);
	void				PutBuiltInType(const char* szClassName, EBuiltInClassType eType);
	uint32				GetNextClassType(void);
};


//////////////////////////////////////////////////////////////////////////
//
// M's data IO and constructor, each unless it is there already.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CClasses::AddConstructorAndIO(void)
{
	if (gcDataTypesIO.GetIO(M::StaticClassName()) == NULL)
	{
		gcDataTypesIO.Add<M>();
	}
	AddConstructor<M>();
}


//////////////////////////////////////////////////////////////////////////
//
// M's class, completed and marked a system class, and its constructor.
// The class is completed from an M constructed on the stack.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CClasses::AddSystemClassAndConstructor(void)
{
	M*				pcObject;
	CStackMemory<>	cStack;

	pcObject = StackConstruct<M>(&cStack);
	pcObject->CBaseObject::CompleteClass(this)->System();
	cStack.Kill();

	AddConstructor<M>();
}


//////////////////////////////////////////////////////////////////////////
//
// M's constructor, unless it is there already.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CClasses::AddConstructor(void)
{
	if (!gcConstructors.Contains(M::StaticClassName()))
	{
		gcConstructors.Add<M>();
	}
}


#endif // __CLASSES_H__

