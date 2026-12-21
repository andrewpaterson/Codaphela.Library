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
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/ArrayVoidPtr.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/DebugOutput.h"
#include "Unknown.h"
#include "Unknowns.h"


CUnknowns	gcUnknowns;
bool		gbUnknowns = false;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::Init(const char* szName, CConstructors* pcConstructors)
{
	CLifeInit<CMallocator> cLifeMalloc =  LifeAlloc<CMemoryAllocator, CMallocator>();
	Init(cLifeMalloc, szName, pcConstructors);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::Init(CLifeInit<CMallocator> cMalloc, const char* szName, CConstructors* pcConstructors)
{
	//Without constructors only Add<M> (and AddExisting) can add: nothing can be added by class name.
	mpcConstructors = pcConstructors;
	if (mpcConstructors)
	{
		mpcConstructors->ValidateMemoryInitialised();
	}

	cMalloc.ConfigureLife(&mcMallocLife, &mpcMalloc);

	mcIterables.Init();
	mcLock.Init();
	mszName.Init(szName);
	miNumElements = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Unknowns of their own (a worker's object system's, whose thread then
// takes no lock that another takes) that allocate from what pcShared's
// allocator does and make what it can make.  What they add can be moved
// to pcShared (MoveTo).
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::InitSharing(CUnknowns* pcShared, const char* szName)
{
	Init(LifeLocal<CMallocator>(pcShared->mpcMalloc), szName, pcShared->mpcConstructors);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::Kill(void)
{
	mszName.Kill();
	mcIterables.Kill();
	mcMallocLife.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::AddExisting(CUnknown* pcExisting, char(*pszDebug)[4])
{
	CUnknownsGuard	cGuard(&mcLock);

	DebugName(pcExisting, pszDebug);

	pcExisting->SetUnknowns(this);
	miNumElements++;

	if (pcExisting->Iterable())
	{
		mcIterables.Add(pcExisting);
	}
	return pcExisting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::Add(const char* szClassName)
{
	return Add(szClassName, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::Add(const char* szClassName, size uiAdditionalSize)
{
	CUnknown* pcUnknown;
	char(*acDebug)[4];

	if (StrEmpty(szClassName))
	{
		gcLogger.Error2(__METHOD__, " No constructor found for class with empty name.", NULL);
		return NULL;
	}
	if (mpcConstructors == NULL)
	{
		gcLogger.Error2(__METHOD__, " Unknowns [", mszName.Text(), "] has no constructors to make class [", szClassName, "].", NULL);
		return NULL;
	}

	{
		CUnknownsGuard	cGuard(&mcLock);

		pcUnknown = (CUnknown*)mpcConstructors->Construct(szClassName, mpcMalloc, uiAdditionalSize, &acDebug);
	}
	if (pcUnknown)
	{
		return AddExisting(pcUnknown, acDebug);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " No constructor found for class [", szClassName, "].", NULL);
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::AddFromHeader(CFileReader* pcFile)
{
	bool		bResult;
	size		iLength;
	char		sz[256];
	char*		psz;
	CUnknown*	pcUnknown;

	bResult = pcFile->ReadStringLength(&iLength);
	if (bResult != true)
	{
		return NULL;
	}

	if (iLength < 256)
	{
		bResult = pcFile->ReadStringChars(sz, iLength);
		if (bResult != true)
		{
			return NULL;
		}
		else
		{
			return Add(sz);
		}
	}
	else
	{
		psz = (char*)gcSystemAllocator.Malloc(iLength + 1);
		if (psz == NULL)
		{
			return NULL;
		}
		bResult = pcFile->ReadStringChars(psz, iLength);
		if (bResult != true)
		{
			gcSystemAllocator.Free(psz);
			return NULL;
		}
		else
		{
			pcUnknown = Add(psz);
			gcSystemAllocator.Free(psz);
			return pcUnknown;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes pcUnknown, which may be NULL, so LoadUnknown can read it back.  A flag before the unknown says whether
// it is NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CUnknowns::SaveUnknown(CFileWriter* pcFile, CUnknown* pcUnknown)
{
	ReturnOnFalse(pcFile->WriteBool(pcUnknown != NULL));
	if (pcUnknown == NULL)
	{
		return true;
	}
	ReturnOnFalse(pcUnknown->SaveHeader(pcFile));
	ReturnOnFalse(pcUnknown->Save(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnknowns::LoadUnknown(CFileReader* pcFile, CUnknown** ppcUnknown)
{
	CUnknown*		pcUnknown;
	bool			bExists;

	*ppcUnknown = NULL;
	ReturnOnFalse(pcFile->ReadBool(&bExists));
	if (!bExists)
	{
		return true;
	}

	pcUnknown = AddFromHeader(pcFile);
	if (!pcUnknown)
	{
		return false;
	}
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
// A collection whose elements are all one type saves them without their
// headers: LoadKnownType knows what to make.
//
//////////////////////////////////////////////////////////////////////////
bool CUnknowns::SaveKnownType(CFileWriter* pcFile, CUnknown* pcUnknown)
{
	ReturnOnFalse(pcFile->WriteBool(pcUnknown != NULL));
	if (pcUnknown == NULL)
	{
		return true;
	}
	return pcUnknown->Save(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnknowns::Remove(CUnknown* pcUnknown)
{
	CUnknowns*	pcThisIn;

	if (pcUnknown == NULL)
	{
		return false;
	}

	pcThisIn = pcUnknown->GetUnknownsThisIn();
	if ((pcThisIn == this) || (pcThisIn == NULL))
	{
		pcUnknown->Kill();  //Unknown.Kill will cause the Unknowns to remove the Unknown from it.
		return true;
	}

	gcLogger.Error2(__METHOD__, " Cannot remove [", pcUnknown->ClassName(), "] from Unknowns [", mszName.Text(), "]: it is in Unknowns [", pcThisIn->mszName.Text(), "].", NULL);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// papcUnknowns, these', become pcTo's: counted, iterated and freed by it.
// Nothing moves in memory, so pcTo must allocate from the same allocator
// (InitSharing).  This's lock is taken before pcTo's.
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::MoveTo(CArrayUnknownPtr* papcUnknowns, CUnknowns* pcTo)
{
	size		i;
	size		uiCount;
	CUnknown*	pcUnknown;

	if (pcTo == this)
	{
		return;
	}
	if (pcTo->mpcMalloc != mpcMalloc)
	{
		gcLogger.Error2(__METHOD__, " Unknowns [", mszName.Text(), "] can't give unknowns to [", pcTo->mszName.Text(), "]: they don't allocate from the same allocator.", NULL);
		return;
	}

	CUnknownsGuard	cGuard(&mcLock);
	CUnknownsGuard	cGuardTo(&pcTo->mcLock);

	uiCount = papcUnknowns->NumElements();
	for (i = 0; i < uiCount; i++)
	{
		pcUnknown = *papcUnknowns->Get(i);
		if (pcUnknown->Iterable())
		{
			mcIterables.Remove(pcUnknown);
			pcTo->mcIterables.Add(pcUnknown);
		}
		pcUnknown->SetUnknowns(pcTo);
	}
	miNumElements -= uiCount;
	pcTo->miNumElements += uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::RemoveInKill(CUnknown* pcUnknown)
{
	//Unknowns kill must call this last.
	//That means that anything inheriting from CUnknown must have a Kill that last calls CUnknown::Kill()
	if (pcUnknown)
	{
		CUnknownsGuard	cGuard(&mcLock);

		if (pcUnknown->Iterable())
		{
			mcIterables.Remove(pcUnknown);
		}
		mpcMalloc->Free(pcUnknown);
		miNumElements--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::RemoveInKill(CArrayUnknownPtr* papcObjectPts)
{
	size			i;
	CUnknown*		pcUnknown;
	CArrayVoidPtr	cArray;
	void**			pvData;
	size			iNumFreed;
	size			uiPtrs;

	if (papcObjectPts)
	{
		CUnknownsGuard	cGuard(&mcLock);

		//Optimise this sometime later as iterables aren't used yet.
		uiPtrs = papcObjectPts->NumElements();
		for (i = 0; i < uiPtrs; i++)
		{
			pcUnknown = *papcObjectPts->Get(i);
			if (pcUnknown->Iterable())
			{
				mcIterables.Remove(pcUnknown);
			}
		}

		pvData = (void**)papcObjectPts->GetData();
		cArray.Fake(pvData, papcObjectPts->NumElements());

		iNumFreed = mpcMalloc->FreeMultiple(&cArray);
		miNumElements -= iNumFreed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::StartIteration(const char* szClassName, SIteratorUnknown* psIter)
{
	return mcIterables.StartIteration(szClassName, psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CUnknowns::Iterate(SIteratorUnknown* psIter)
{
	return mcIterables.Iterate(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::DebugName(CUnknown* pcUnknown, char (*pszDebug)[4])
{
	const char*	sz;
	char		szDebug[4];
	size		iLen;

	if (pszDebug)
	{
		sz = pcUnknown->ClassName();
		iLen = StrLen(sz);
		if (iLen >= 5)
		{
			szDebug[0] = sz[1];
			szDebug[1] = sz[2];
			szDebug[2] = sz[iLen - 2];
			szDebug[3] = sz[iLen - 1];
		}
		else
		{
			szDebug[0] = 0;
			szDebug[1] = 0;
			szDebug[2] = 0;
			szDebug[3] = 0;
			memcpy(szDebug, sz, iLen);
		}

		(*pszDebug)[0] = szDebug[0];
		(*pszDebug)[1] = szDebug[1];
		(*pszDebug)[2] = szDebug[2];
		(*pszDebug)[3] = szDebug[3];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::DumpAllocationDetail(CUnknown* pcUnknown)
{
	SGeneralMemoryAllocation*	psAlloc;
	CChars				sz;

	psAlloc = GENERAL_MEMORY_GET_ALLOCATION(pcUnknown);
	if (!IsFreed(pcUnknown))
	{
		sz.Init();
		sz.Append("DebugName: ");
		sz.Append(psAlloc->szDebug, 4);
		sz.AppendNewLine();
		sz.Append("Size: ");
		sz.Append(psAlloc->uiSize);
		sz.AppendNewLine();
		sz.Append("AllocCount: ");
		sz.Append(psAlloc->uiAllocCount);
		sz.AppendNewLine();
		sz.Append("Node: ");
		if (StringCompare(mpcMalloc->ShortName(), "CMemoryAllocator") == 0)
		{
			sz.AppendPointer(((CMemoryAllocator*)mpcMalloc)->GetMemory()->GetNode(pcUnknown));
		}
		else
		{
			sz.Append("Unknown");
		}
		sz.AppendNewLine();

		sz.Dump();
		sz.Kill();
	}
	else
	{
		sz.Init("Freed CUnknown.\n");
		sz.Append("AllocCount: ");
		sz.Append(psAlloc->uiAllocCount);
		sz.AppendNewLine();
		sz.Dump();
		sz.Kill();
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnknowns::Dump(void)
{
	SMemoryIterator		sIter;
	SMemory				sMemory;
	CUnknown*			pcUnknown;
	CChars				sz;
	CMemoryAllocator*	pcAlloc;
	CGeneralMemory*		pcMemory;
	size				uiCount;

	sz.Init();
	sz.Append("------------------");
	sz.AppendNewLine();
	sz.Append("Num Unknowns: ");
	sz.Append(miNumElements);
	sz.AppendNewLine();
	sz.Append("------------------");
	sz.AppendNewLine();
	sz.DumpKill();

	uiCount = 0;
	if (StringCompare(mpcMalloc->ShortName(), "CMemoryAllocator") == 0)
	{
		pcAlloc = (CMemoryAllocator*)mpcMalloc;
		pcMemory = pcAlloc->GetMemory();
		sMemory = pcMemory->StartIteration(&sIter);
		while (sMemory.bValid)
		{
			pcUnknown = (CUnknown*)sMemory.pvMem;
			DumpAllocationDetail(pcUnknown);
			EngineOutput("\n");
			sMemory = pcMemory->Iterate(&sIter);
			uiCount++;
		}
	}

	sz.Init();
	sz.Append("------------------");
	sz.AppendNewLine();
	sz.Append("Counted Unknowns: ");
	sz.Append(uiCount);
	sz.AppendNewLine();
	sz.Append("------------------");
	sz.AppendNewLine();
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnknowns::IsFreed(CUnknown* pcUnknown)
{
#ifdef _DEBUG
	SGeneralMemoryAllocation*	psAlloc;
	size						i;
	uint8*						puiHeader;

	//Freeing fills the header after uiSize, see CGeneralMemory::DeallocateInFreeList.
	psAlloc = GENERAL_MEMORY_GET_ALLOCATION(pcUnknown);
	puiHeader = (uint8*)psAlloc;
	for (i = sizeof(psAlloc->uiSize); i < sizeof(SGeneralMemoryAllocation); i++)
	{
		if (puiHeader[i] != MEMORY_FREED_FILL)
		{
			return false;
		}
	}
	return true;
#else // _DEBUG;

	//Actually we don't know.
	return false;
#endif // _DEBUG;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnknowns::NumElements(void) const
{
	return miNumElements;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUnknowns::GetIterableListsHeadNumElements(void)
{
	CIterableList*	pcHead;

	pcHead = mcIterables.mcIterableLists.GetHead();
	return pcHead ? pcHead->mcFreeListPtrs.NumElements() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CConstructors* CUnknowns::GetConstructors(void) const
{
	return mpcConstructors;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void UnknownsInit(void)
{
	//The global unknowns, which every object in gcObjects is one of, are allocated by gcSystemAllocator: on the hosts
	//the allocator with a store for each thread (BaseLib's CThreadMallocator), which made an OPMalloc and free 14%
	//quicker than a CMemoryAllocator of their own did.  What that gave up: Dump can't
	//go through them one by one, and those still there at UnknownsKill aren't freed with their allocator.
	if (gbUnknowns)
	{
		gcLogger.Error("Unknowns has already been initialised.");
		return;
	}

	gcUnknowns.Init(LifeLocal<CMallocator>(&gcSystemAllocator), "Global", &gcConstructors);
	gbUnknowns = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void UnknownsKill(void)
{
	if (!gbUnknowns)
	{
		gcLogger.Error("Unknowns has already been Killed.");
		return;
	}

	gcUnknowns.Kill();
	gbUnknowns = false;
}

