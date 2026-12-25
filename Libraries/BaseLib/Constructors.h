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
#ifndef __CONSTRUCTORS_H__
#define __CONSTRUCTORS_H__
#include "StackMemory.h"
#include "MapStringBlock.h"


//Makes an object of a class from the class's name, by copying a made one.
//Design page: Docs/libraries/baselib/types.md
class CConstructors
{
protected:
	CMapStringBlock		mcConstructors;

public:
						void	Init(void);
						void	Kill(void);

	template<class M>	M*		Add(const char* szClassName);
	template<class M>	M*		Add(void);

	template<class M>	M*		Get(void);
	template<class M>	M*		Get(size* puiSize);
						void*	Get(const char* szConstructorName, size* puiSize);

						void*	Construct(const char* szConstructorName);
						void*	Construct(const char* szConstructorName, CMallocator* pcMalloc, char(**pacDebugName)[4] = NULL);
						void*	Construct(const char* szConstructorName, CMallocator* pcMalloc, size uiAdditionalSize, char(**pacDebugName)[4] = NULL);
						size	NumConstructors(void);

						bool	Contains(const char* szName);

						bool	ValidateMemoryInitialised(void);

protected:
						bool	ValidateNotAdded(const char* szClassName);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* StackConstruct(CStackMemory<>* pcStack)
{
	M*		pvM;
	size	iSize;

	iSize = sizeof(M);
	pvM = (M*)pcStack->Init(iSize);
	if (pvM == NULL)
	{
		return NULL;
	}
	memset(pvM, 0, iSize);
	new(pvM) M();
	return pvM;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CConstructors::Add(const char* szClassName)
{
	M*		pvM;
	int		iSize;

	if (!ValidateNotAdded(szClassName))
	{
		return NULL;
	}

	iSize = sizeof(M);
	pvM = (M*)mcConstructors.Put(szClassName, iSize);
	if (pvM == NULL)
	{
		return NULL;
	}
	memset(pvM, 0, iSize);
	new(pvM) M();
	return pvM;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CConstructors::Add(void)
{
	M*				pvM;
	size			iSize;
	CStackMemory<>	cStack;  //Stop the destructor being called on M so we can't just declare M on the stack.
	const char*		szClassName;
	bool			bResult;

	pvM = StackConstruct<M>(&cStack);
	if (pvM == NULL)
	{
		return NULL;
	}
	szClassName = pvM->ClassName();
	if (!ValidateNotAdded(szClassName))
	{
		cStack.Kill();
		return NULL;
	}

	iSize = pvM->ClassSize();
	bResult = mcConstructors.Put(szClassName, pvM, iSize);
	if (!bResult)
	{
		cStack.Kill();
		return NULL;
	}
	pvM = (M*)mcConstructors.Get(szClassName);
	cStack.Kill();
	return pvM;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CConstructors::Get(void)
{
	M*				pvM1;
	M*				pvM2;
	CStackMemory<>	cStack;
	const char*		szClassName;

	pvM1 = StackConstruct<M>(&cStack);
	if (pvM1 == NULL)
	{
		return NULL;
	}
	szClassName = pvM1->ClassName();
	pvM2 = (M*)mcConstructors.Get(szClassName);
	if (pvM2)
	{
		if (StringCompare(pvM2->ClassName(), szClassName) == 0)
		{
			cStack.Kill();
			return pvM2;
		}
	}
	cStack.Kill();
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CConstructors::Get(size* puiSize)
{
	M*				pvM1;
	M*				pvM2;
	CStackMemory<>	cStack;
	const char*		szClassName;

	pvM1 = StackConstruct<M>(&cStack);
	if (pvM1 == NULL)
	{
		return NULL;
	}
	szClassName = pvM1->ClassName();
	pvM2 = (M*)mcConstructors.Get(szClassName, puiSize);
	if (pvM2)
	{
		if (StringCompare(pvM2->ClassName(), szClassName) == 0)
		{
			cStack.Kill();
			return pvM2;
		}
	}
	cStack.Kill();
	return NULL;
}

#endif // __CONSTRUCTORS_H__

