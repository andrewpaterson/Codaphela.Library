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
#include "ObjectRemapFrom.h"
#include "ObjectsThreads.h"


//////////////////////////////////////////////////////////////////////////
//
// What points to pcOld (or its embedded objects) points to pcNew instead,
// and pcOld is killed.
//
//////////////////////////////////////////////////////////////////////////
size CObjectRemapFrom::Remap(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	size	iCount;
	bool	bHeapFromChanged;

	bHeapFromChanged = pcOld->HasHeapFroms();
	iCount = RemapFroms(pcOld, pcNew, true);
	pcOld->KillInternal(bHeapFromChanged, true);
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// What points to pcOld (or its embedded objects) points to pcNew instead.
// Pointers to an embedded object pcNew doesn't have are left for pcOld's
// Kill to clear.
//
// Without bPoint they become pcNew's froms, but each goes on pointing to
// pcOld until PointFroms: other threads mustn't see pcNew yet.
//
//////////////////////////////////////////////////////////////////////////
size CObjectRemapFrom::RemapFroms(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew, bool bPoint)
{
	size				iCount;
	CEmbeddedObject*	pcEmbeddedOld;
	size				iNumEmbedded;
	CEmbeddedObject*	pcEmbeddedNew;
	size				i;

	iNumEmbedded = CalculateNumEmbedded(pcOld, pcNew);
	iCount = 0;

	for (i = 0; i < iNumEmbedded; i++)
	{
		pcEmbeddedOld = pcOld->GetEmbeddedObject(i);
		pcEmbeddedNew = pcNew->GetEmbeddedObject(i);

		iCount += RemapEmbedded(pcEmbeddedNew, pcEmbeddedOld, bPoint);
	}

	//An embedded object pcNew doesn't have (it is of a class with fewer) keeps its froms until pcOld is killed, which
	//clears the pointers to it.  That's on purpose, but the pointers lose what they pointed to, so it's a warning.
	WarnDroppedEmbedded(pcOld, iNumEmbedded);
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// What points to pcOld points to pcNew instead: its heap froms, its stack
// froms (and any thread's) and its weak froms.
//
//////////////////////////////////////////////////////////////////////////
size CObjectRemapFrom::RemapEmbedded(CEmbeddedObject* pcNew, CEmbeddedObject* pcOld, bool bPoint)
{
	size				iNumHeapFroms;
	size				i;
	CBaseObject*		pvFrom;
	size				iCount;
	CStackPointer*		pcStackPointer;
	CStackPointer*		pcFirstStackPointer;
	SStackPointer*		psStackPointer;

	iCount = 0;

	iNumHeapFroms = pcOld->CEmbeddedObject::NumHeapFroms();
	for (i = 0; i < iNumHeapFroms; i++)
	{
		pvFrom = pcOld->CEmbeddedObject::GetHeapFrom(i);
		if (pvFrom->GetEmbeddingContainer() == pcOld->GetEmbeddingContainer())
		{
			//The old object points to itself.  That pointer is killed with the old object so it must not be moved to the new object.
			continue;
		}
		if (bPoint)
		{
			iCount += pvFrom->RemapPointerTos(pcOld, pcNew);
		}

		if (pcNew->IsInitialised())
		{
			pcNew->AddHeapFrom(pvFrom, false);
		}
		else
		{
			//If the object is not initialised it cannot point to any other objects
			//This means this dist to root calculation for tos can be skipped.
			pcNew->AddHeapPointerForRemap(pvFrom);
			pcNew->SetDistToRoot(pcOld->GetDistToRoot());
		}
	}

	pcFirstStackPointer = pcOld->GetFirstStackFrom();
	pcStackPointer = pcFirstStackPointer;
	if (pcStackPointer)
	{
		while (bPoint && pcStackPointer)
		{
			psStackPointer = pcStackPointer->Get();
			if (psStackPointer->eType == SPT_Pointer)
			{
				psStackPointer->u.pcPointer->UnsafePointTo(pcNew);
				iCount++;
			}
			else if (psStackPointer->eType == SPT_Collection)
			{
				iCount += psStackPointer->u.pcCollection->RemapPointerTos(pcOld, pcNew);
			}
			else
			{
				gcLogger.Error2(__METHOD__, " Unknown Stack Pointer Type.", NULL);
			}
			pcStackPointer = pcStackPointer->GetNext();
		}
		pcNew->AddStackPointersForRemap(pcFirstStackPointer);
	}
	iCount += ThreadStackFromsRemap(pcOld, pcNew, bPoint);

	//Weak references follow the object, as its pointers do.
	pcOld->GetObjectsOrDefault()->MoveWeakFroms(pcOld, pcNew);

	pcOld->PostRemapFroms();

	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of RemapFroms without bPoint: pcNew's froms (and those of its
// embedded objects) that still point to pcOld are pointed to pcNew.
//
//////////////////////////////////////////////////////////////////////////
void CObjectRemapFrom::PointFroms(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	size	uiNumEmbedded;
	size	i;

	uiNumEmbedded = CalculateNumEmbedded(pcOld, pcNew);
	for (i = 0; i < uiNumEmbedded; i++)
	{
		PointEmbedded(pcOld->GetEmbeddedObject(i), pcNew->GetEmbeddedObject(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectRemapFrom::PointEmbedded(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	size				uiNumHeapFroms;
	size				i;
	CStackPointer*		pcStackPointer;
	SStackPointer*		psStackPointer;

	uiNumHeapFroms = pcNew->CEmbeddedObject::NumHeapFroms();
	for (i = 0; i < uiNumHeapFroms; i++)
	{
		pcNew->CEmbeddedObject::GetHeapFrom(i)->RemapPointerTos(pcOld, pcNew);
	}

	for (pcStackPointer = pcNew->GetFirstStackFrom(); pcStackPointer != NULL; pcStackPointer = pcStackPointer->GetNext())
	{
		psStackPointer = pcStackPointer->Get();
		if (psStackPointer->eType == SPT_Collection)
		{
			psStackPointer->u.pcCollection->RemapPointerTos(pcOld, pcNew);
		}
		else if (psStackPointer->u.pcPointer->Object() == pcOld)
		{
			psStackPointer->u.pcPointer->UnsafePointTo(pcNew);
		}
	}
	ThreadStackFromsPoint(pcNew);
}


//////////////////////////////////////////////////////////////////////////
//
// pcOld's embedded objects from uiNumRemapped on have no place in the
// object it was remapped to: a warning for each that is pointed to.
//
//////////////////////////////////////////////////////////////////////////
void CObjectRemapFrom::WarnDroppedEmbedded(CEmbeddedObject* pcOld, size uiNumRemapped)
{
	size				i;
	size				uiNumEmbedded;
	CEmbeddedObject*	pcEmbedded;

	uiNumEmbedded = pcOld->NumEmbedded();
	for (i = uiNumRemapped; i < uiNumEmbedded; i++)
	{
		pcEmbedded = pcOld->GetEmbeddedObject(i);
		if ((pcEmbedded->CEmbeddedObject::NumHeapFroms() != 0) || (pcEmbedded->CEmbeddedObject::NumStackFroms() != 0))
		{
			gcLogger.Warning2(__METHOD__, " Object {", ObjectToString(pcOld), "} was remapped to one without its embedded object [", SizeToString(i), "]: the pointers to it are cleared.", NULL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjectRemapFrom::CalculateNumEmbedded(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	size	iNumEmbeddedOld;
	size	iNumEmbeddedNew;
	size	iNumEmbedded;

	iNumEmbeddedNew = pcNew->NumEmbedded();
	iNumEmbeddedOld = pcOld->NumEmbedded();

	iNumEmbedded = iNumEmbeddedNew;
	if (iNumEmbeddedOld < iNumEmbeddedNew)
	{
		iNumEmbedded = iNumEmbeddedOld;
	}

	return iNumEmbedded;
}

