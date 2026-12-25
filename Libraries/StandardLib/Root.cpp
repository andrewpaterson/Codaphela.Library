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
#include "Objects.h"
#include "ObjectWriter.h"
#include "ObjectReader.h"
#include "Root.h"
#include "ObjectsLock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRoot::CRoot()
{
	SetDistToRoot(ROOT_DIST_TO_ROOT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Init(void)
{
	PreInit();
	CreateSet();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::KillInternal(bool bHeapFromChanged, bool bValidateNotEmbedded)
{
	mpObjects->Kill();
	if (mpTransientObjects.IsNotNull())
	{
		mpTransientObjects->Kill();
	}
	CBaseObject::KillInternal(bHeapFromChanged, bValidateNotEmbedded);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Class(void)
{
	M_Pointer(mpObjects);
	M_TransientPointer(mpTransientObjects);  //Made again when a transient object is next added.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::CreateSet(void)
{
	OBJECTS_INSIDE();

	mpObjects = GetObjectsThisIn()->Malloc<CSetObject>(LT_Persistent);
	mpObjects->Init(false);
	mpObjects->MakeSubRoot();
}


//////////////////////////////////////////////////////////////////////////
//
// The set of the transient objects added, itself transient: the saved set
// never has a transient member.
//
//////////////////////////////////////////////////////////////////////////
void CRoot::CreateTransientSet(void)
{
	OBJECTS_INSIDE();

	mpTransientObjects = GetObjectsThisIn()->Malloc<CSetObject>(LT_Transient);
	mpTransientObjects->Init(false);
	mpTransientObjects->MakeSubRoot();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::NullifySet(void)
{
	OBJECTS_INSIDE();

	mpObjects = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The lock is held from before the transient set is looked for: of two
// threads that each add the first transient object, one makes the set.
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Add(CPointer& pObject)
{
	OBJECTS_WRITE();

	if (pObject.IsNull())
	{
		return;
	}

	if (pObject.Object()->GetEmbeddingContainer()->IsTransient())
	{
		if (mpTransientObjects.IsNull())
		{
			CreateTransientSet();
		}
		mpTransientObjects->Add(pObject);
	}
	else
	{
		mpObjects->Add(pObject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::Remove(CPointer& pObject)
{
	OBJECTS_WRITE();

	if (pObject.IsNull())
	{
		return false;
	}
	if (pObject.Object()->GetEmbeddingContainer()->IsTransient())
	{
		return mpTransientObjects.IsNotNull() && mpTransientObjects->Remove(pObject);
	}
	return mpObjects->Remove(pObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::Remove(CBaseObject* pcObject)
{
	OBJECTS_WRITE();

	if ((pcObject != NULL) && pcObject->IsTransient())
	{
		return mpTransientObjects.IsNotNull() && mpTransientObjects->Remove(pcObject);
	}
	return mpObjects->Remove(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::RemoveAll(void)
{
	OBJECTS_WRITE();

	size	uiNumFreeObjects;

	uiNumFreeObjects = 0;
	{
		Ptr<CFreeObjects>	pFree;

		pFree = Get<CFreeObjects>(FREE_OBJECTS_NAME);
		if (pFree.IsNotNull())
		{
			uiNumFreeObjects = pFree->NumObjects();
		}
	}

	if (uiNumFreeObjects != 0)
	{
		//Removing FreeObjects from the Root would kill the objects in it out from under their owners.
		gcLogger.Error2(__METHOD__, " Cannot remove all objects from Root while [", FREE_OBJECTS_NAME, "] contains [", SizeToString(uiNumFreeObjects), "] objects.  Every free Object must be removed first.", NULL);
		return false;
	}

	mpObjects->RemoveAll();
	if (mpTransientObjects.IsNotNull())
	{
		//Let go of too, as it was before a transient object was added: made again when one next is.
		mpTransientObjects->RemoveAll();
		mpTransientObjects = NULL;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::IsRoot(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::IsSubRoot(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CRoot::UnsafeGet(size iIndex)
{
	OBJECTS_READ();

	size	uiNumSaved;

	//The saved set's objects, then the transient set's.
	mpObjects.Dereference();
	uiNumSaved = mpObjects->NumElements();
	if ((iIndex >= uiNumSaved) && mpTransientObjects.IsNotNull())
	{
		CPointer pTransient = mpTransientObjects->UnsafeGet(iIndex - uiNumSaved);
		return pTransient;
	}
	CPointer pObject = mpObjects->UnsafeGet(iIndex);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The root's object named szObjectName, as it is (a hollow is left
// hollow).  Once the root's set is in memory so are its objects, if only
// as hollows, so the name is looked up in memory and the object is the
// root's if either set points to it.  An object of that name that isn't
// the root's is Null, and isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
CPointer CRoot::Get(const char* szObjectName)
{
	OBJECTS_READ();

	CBaseObject*	pcObject;
	CPointer		pObject;

	if (StrEmpty(szObjectName) || mpObjects.IsNull())
	{
		return Null();
	}

	mpObjects.Dereference();
	pcObject = GetObjectsThisIn()->GetFromMemory(szObjectName);
	if (pcObject == NULL)
	{
		return Null();
	}
	if (!pcObject->ContainsFrom(&mpObjects) && (mpTransientObjects.IsNull() || !pcObject->ContainsFrom(&mpTransientObjects)))
	{
		return Null();
	}

	pObject.AssignObjectInside(pcObject);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSetObject> CRoot::GetAll(void)
{
	OBJECTS_READ();

	Ptr<CSetObject>		pAll;

	pAll.AssignObjectInside(&mpObjects);
	return pAll;
}


//////////////////////////////////////////////////////////////////////////
//
// The set of the transient objects added; Null if none has been since the
// root was made or loaded.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSetObject> CRoot::GetAllTransient(void)
{
	OBJECTS_READ();

	Ptr<CSetObject>		pAll;

	if (mpTransientObjects.IsNotNull())
	{
		pAll.AssignObjectInside(&mpTransientObjects);
	}
	return pAll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSetObject* CRoot::TestGetSet(void)
{
	return	&mpObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoot::IsSetHollow(void) const
{
	OBJECTS_READ();

	return mpObjects.IsHollow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRoot::NumObjects(void)
{
	OBJECTS_READ();

	size	uiNumObjects;

	uiNumObjects = mpObjects->NumElements();
	if (mpTransientObjects.IsNotNull())
	{
		uiNumObjects += mpTransientObjects->NumElements();
	}
	return uiNumObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::TouchAll(void)
{
	mpObjects->TouchAll();
	if (mpTransientObjects.IsNotNull())
	{
		mpTransientObjects->TouchAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::KillAll(void)
{
	mpObjects->KillAll();
	if (mpTransientObjects.IsNotNull())
	{
		mpTransientObjects->KillAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Add(CPointer& pO1, CPointer& pO2)
{
	Add(pO1);
	Add(pO2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoot::Add(CPointer& pO1, CPointer& pO2, CPointer& pO3)
{
	Add(pO1);
	Add(pO2);
	Add(pO3);
}


