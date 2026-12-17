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
#ifndef __POINTER_H__
#define __POINTER_H__
#include "BaseLib/Logger.h"
#include "PointerObject.h"


class CObject;
//noinspection NamingConvention: the object system's strong pointer is named as the pointer it stands for (Ptr<CFoo>), as Weak is.
template<class M = CEmbeddedObject>
class Ptr : public CPointer
{
public:
			Ptr() : CPointer() {};
			Ptr(CEmbeddedObject* pcObject) : CPointer(pcObject) {};
			Ptr(CPointer& pPointer) : CPointer(pPointer) {};
			Ptr(const CPointer& pPointer) : CPointer(pPointer) {};
			Ptr(Ptr& cPointer) : CPointer(cPointer) {};
			Ptr(const Ptr& cPointer) : CPointer(cPointer) {};

			using CPointer::operator =;
			Ptr&	operator = (const Ptr& cPointer) { CPointer::operator = (cPointer); return *this; };

	M*		operator -> ();
	M*		operator & ();  //The address of the object this points to, as CPointer's.

	Ptr<M>	operator + (Ptr<M> obj);
	Ptr<M>	operator + (const char* sz);

	explicit operator bool() const;

	bool			IsInstanceOfTemplateClass(void);
	const char*		TemplateClassName(void);
};


bool FailValidPointerClassAllowNull(const char* szMethod, const char* szParameter, const char* szInstanceClassName, const char* szExpectedClassName);
#define ValidatePtr(p) do { if (!(p).IsInstanceOfTemplateClass()) { FailValidPointerClassAllowNull(__METHOD__, #p, (p)->ClassName(), (p).TemplateClassName()); } } while (false)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* Ptr<M>::operator -> ()
{
	return (M*)DereferenceArrow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* Ptr<M>::operator & ()
{
	return (M*)Dereference();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> Ptr<M>::operator + (Ptr<M> pObject)
{
	M*	p = (M*)DereferenceArrow();

	if (p)
	{
		return p->AddOperator(pObject);
	}
	else
	{
		return Ptr();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> Ptr<M>::operator + (const char* sz)
{
	M* p = (M*)DereferenceArrow();

	if (p)
	{
		return p->AddOperator(sz);
	}
	else
	{
		return Ptr();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M>::operator bool() const
{
	return IsNotNull();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool Ptr<M>::IsInstanceOfTemplateClass(void)
{
	//True if the object is an M (or a class derived from M), or there is no object.  A hollow object is loaded first.
	CEmbeddedObject*	pcObject;

	pcObject = Dereference();
	return (pcObject == NULL) || (dynamic_cast<M*>(pcObject) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
const char* Ptr<M>::TemplateClassName(void)
{
	return M::StaticClassName();
}

#endif // __POINTER_H__


