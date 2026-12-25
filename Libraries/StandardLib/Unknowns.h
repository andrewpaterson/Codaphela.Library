/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#ifndef __UNKNOWNS_H__
#define __UNKNOWNS_H__
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/Constructors.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LifeCycle.h"
#include "BaseLib/SpinLock.h"
#include "BaseLib/ErrorTypes.h"
#include "ArrayUnknownPtr.h"
#include "Iterables.h"
#include "ObjectsLock.h"


#define UMalloc(classtype)	((classtype*)gcUnknowns.Add<classtype>())
#define UFree(object) (gcUnknowns.Remove(object), (object) = NULL)

//Holds an unknowns' lock to the end of the block, when threads are sharing objects (ObjectsLocking): unknowns are
//added and removed by any thread, objects or not, and their allocator, count and iterables are one thread's at a time.
//It is not the object system's lock, and not taken again by a thread that holds it.
class CUnknownsGuard
{
protected:
	CSpinLock*	mpcLock;

public:
	CUnknownsGuard(CSpinLock* pcLock);
	~CUnknownsGuard();
};


class CUnknowns
{
protected:
	//noinspection LockConsistency: changed under mcLock; a walk of them isn't, and is only right while no other thread adds or frees (nothing but the tests walks them).
	CIterables				mcIterables;
	CChars					mszName;
	CConstructors*			mpcConstructors;
	CLife<CMallocator>		mcMallocLife;
	CMallocator*			mpcMalloc;
	//noinspection LockConsistency: changed under mcLock; read without it for a count that can be old as soon as it is returned either way.
	size					miNumElements;
	CSpinLock				mcLock;			//Over mpcMalloc's memory, miNumElements and mcIterables.  See CUnknownsGuard.

public:
						void			Init(const char* szName, CConstructors* pcConstructors);
						void			Init(CLifeInit<CMallocator> cMalloc, const char* szName, CConstructors* pcConstructors);
						void			InitSharing(CUnknowns* pcShared, const char* szName);  //pcShared's allocator and constructors: what it adds can be moved to pcShared.
						void			Kill(void);

						bool			Remove(CUnknown* pcUnknown);
						void			MoveTo(CArrayUnknownPtr* papcUnknowns, CUnknowns* pcTo);

	template<class M>	M*				Add(void);
	template<class M>	M*				Add(size uiAdditionalSize);
						CUnknown*		Add(const char* szClassName);
						CUnknown*		Add(const char* szClassName, size uiAdditionalSize);
						CUnknown*		AddFromHeader(CFileReader* pcFile);


	template<class M>	void			AddConstructor(void);
	template<class M>	M*				GetConstructor(void) const;
	template<class M>	M*				GetConstructor(size* puiSize);
						CConstructors*	GetConstructors(void) const;
						bool			LoadUnknown(CFileReader* pcFile, CUnknown** ppcUnknown);
						bool			SaveUnknown(CFileWriter* pcFile, CUnknown* pcUnknown);
	template<class M>	bool			LoadKnownType(CFileReader* pcFile, CUnknown** ppcUnknown);
	template<class M>	M*				KeptOrFreed(M* pcUnknown, bool bKept);
						bool			SaveKnownType(CFileWriter* pcFile, CUnknown* pcUnknown);

						//Iterable stuff.
	template<class M>	M*				StartIteration(SIteratorTemplate<M>* psIter);
	template<class M>	M*				Iterate(SIteratorTemplate<M>* psIter);
						CUnknown*		StartIteration(const char* szClassName, SIteratorUnknown* psIter);
						CUnknown*		Iterate(SIteratorUnknown* psIter);
	template<class M>	void			RemoveDuringIteration(SIteratorTemplate<M>* psIter);

						//Debug stuff
						void			DumpAllocationDetail(CUnknown* pcUnknown);
						size			NumElements(void) const;
						void			Dump(void);

						size			GetIterableListsHeadNumElements(void);

						void			RemoveInKill(CUnknown* pcUnknown);
						void			RemoveInKill(CArrayUnknownPtr* papcObjectPts);

protected:
						CUnknown*		AddExisting(CUnknown* pcExisting, char(*pszDebug)[4]);
						void			DebugName(CUnknown* pcUnknown, char (*pszDebug)[4]);
						bool			IsFreed(CUnknown* pcUnknown);
};


extern CUnknowns	gcUnknowns;
extern bool			gbUnknowns;


void UnknownsInit(void);
void UnknownsKill(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline CUnknownsGuard::CUnknownsGuard(CSpinLock* pcLock)
{
	mpcLock = IsObjectsLocking() ? pcLock : NULL;
	if (mpcLock)
	{
		mpcLock->Lock();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline CUnknownsGuard::~CUnknownsGuard()
{
	if (mpcLock)
	{
		mpcLock->Unlock();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::Add(void)
{
	return Add<M>(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::KeptOrFreed(M* pcUnknown, bool bKept)
{
	//pcUnknown was allocated (not initialised) for a container to keep: if it didn't, it is freed but not killed.
	if (bKept)
	{
		return pcUnknown;
	}
	RemoveInKill(pcUnknown);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CUnknowns::LoadKnownType(CFileReader* pcFile, CUnknown** ppcUnknown)
{
	M*		pcUnknown;
	bool	bExists;

	*ppcUnknown = NULL;
	ReturnOnFalse(pcFile->ReadBool(&bExists));
	if (!bExists)
	{
		return true;
	}

	pcUnknown = Add<M>();
	if (!pcUnknown->Load(pcFile))
	{
		pcUnknown->Kill();
		return false;
	}
	*ppcUnknown = pcUnknown;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::Add(size uiAdditionalSize)
{
	M*			pv;
	char(*		acDebug)[4];
	size		uiSize;

	static_assert(__is_base_of(CUnknown, M), "Only classes derived from CUnknown can be added to Unknowns.");

	uiSize = sizeof(M);
	{
		CUnknownsGuard	cGuard(&mcLock);

		pv = (M*)mpcMalloc->Malloc(uiSize + uiAdditionalSize, &acDebug);
	}
	if (pv == NULL)
	{
		return NULL;
	}

	memset(pv, 0, uiSize + uiAdditionalSize);
	new(pv) M();
	return (M*)AddExisting(pv, acDebug);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::StartIteration(SIteratorTemplate<M>* psIter)
{
	return mcIterables.StartIteration(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::Iterate(SIteratorTemplate<M>* psIter)
{
	return mcIterables.Iterate(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CUnknowns::RemoveDuringIteration(SIteratorTemplate<M>* psIter)
{
	mcIterables.RemoveDuringIteration(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CUnknowns::AddConstructor(void)
{
	if (IsObjectsLocking())
	{
		//The constructors are looked up by every thread that allocates by class name, with nothing locked.
		gcLogger.Error2(__METHOD__, " Constructors are added before objects are shared between threads (ObjectsLocking).", NULL);
	}
	else if (mpcConstructors)
	{
		mpcConstructors->Add<M>();
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Constructors for Unknowns is NULL.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::GetConstructor(void) const
{
	if (mpcConstructors)
	{
		return mpcConstructors->Get<M>();
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Constructors for Unknowns is NULL.", NULL);
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CUnknowns::GetConstructor(size* puiSize)
{
	if (mpcConstructors)
	{
		return mpcConstructors->Get<M>(puiSize);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Constructors for Unknowns is NULL.", NULL);
		return NULL;
	}

}


#endif // __UNKNOWNS_H__

