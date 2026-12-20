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
#ifndef __ROOT_H__
#define __ROOT_H__
#include "SetObject.h"
#include "Object.h"
#include "Pointer.h"


class CObjects;
class CRoot : public CObject
{
friend class CObjects;
friend class CUnknowns;
CONSTRUCTABLE(CRoot)
DESTRUCTABLE(CRoot)
protected:
	Ptr<CSetObject>		mpObjects;  //The persistent objects added: saved.
	Ptr<CSetObject>		mpTransientObjects;  //The transient ones, never saved: made when one is first added.

public:
						CRoot();

						void			Init(void);
						void			Class(void) override;
						void			Free(void) override;

						void			Add(CPointer& pObject);
						bool			Remove(CPointer& pObject);
						bool			Remove(CBaseObject* pcObject);
						bool			RemoveAll(void);
						bool			IsRoot(void) const override;
						bool			IsSubRoot(void) const override;

						CPointer		UnsafeGet(size iIndex);
	template<class M>	Ptr<M>			UnsafeGet(size iIndex);
						CPointer		Get(const char* szObjectName);
	template<class M>	Ptr<M>			Get(const char* szObjectName);
						Ptr<CSetObject>	GetAll(void);
	//noinspection UnusedLibraryFunction: the transient set beside GetAll's saved one; TestStandardLib, which the analysed solutions don't build, reads it.
						Ptr<CSetObject>	GetAllTransient(void);
	template<class M>	Ptr<M>			GetFirst(void);
						size			NumObjects(void);

						void			CreateSet(void);
						void			CreateTransientSet(void);
						void			NullifySet(void);
						CSetObject*		TestGetSet(void);
						bool			IsSetHollow(void) const;

						void			Add(CPointer& pO1, CPointer& pO2);
						void			Add(CPointer& pO1, CPointer& pO2, CPointer& pO3);

						void			TouchAll(void);
						void			KillAll(void);
protected:
						void			KillInternal(bool bHeapFromChanged, bool bValidateNotEmbedded) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CRoot::UnsafeGet(size iIndex)
{
	Ptr<M> pM = UnsafeGet(iIndex);
	return pM;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CRoot::Get(const char* szObjectName)
{
	Ptr<M> pM = Get(szObjectName);
	return pM;
}


template<class M>
Ptr<M> CRoot::GetFirst(void)
{
	return UnsafeGet<M>(0);
}

#endif // __ROOT_H__

