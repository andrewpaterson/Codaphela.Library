#include "PointerFunctions.h"
#include "Chars.h"
#include "FatInfoSectorCache.h"


//The W65C816 has these in FatInfoSectorCacheW65C816.asm (all but Dump).
#ifndef __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatSectorCache::Init(uint32 uiInfoSector, uint64 uiCreationStamp) noexcept
{
	muiInfoSector = uiInfoSector;
	muiLocks = 0;
	mbDirty = false;
	muiCreationStamp = uiCreationStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CFatSectorCache::GetCache(void) const noexcept
{
	return RemapSinglePointer(this, sizeof(CFatSectorCache));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatSectorCache::Lock(void) noexcept
{
	muiLocks++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatSectorCache::Unlock(void) noexcept
{
	if (muiLocks != 0)
	{
		muiLocks--;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatSectorCache::Dirty(void) noexcept
{
	mbDirty = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatInfoSectorCache::Init(CFileDrive* pcDrive, uint16 uiMinimumUnlockedCaches) noexcept
{
	mpcDrive = pcDrive;
	muiSectorSize = pcDrive->GetSectorSize();

	mllcCachedSectors.Init();
	muiMinimumUnlockedCaches = uiMinimumUnlockedCaches;
	muiCaches = 0;
	muiCreationStamp = 0;
	SetFats(0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::Kill(void) noexcept
{
	CFatSectorCache*	pcCachedSector;
	uint32				uiLockCount;

	uiLockCount = 0;
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiInfoSector != NO_SECTOR_CACHED)
		{
			uiLockCount += pcCachedSector->muiLocks;
		}
		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	mllcCachedSectors.Kill();

	return uiLockCount == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the FAT is: uiCopies of it, of uiSectors each, from uiFirstSector.
// A changed sector of the first is written to all of them.  With one copy or
// none (as after Init) a sector is written where it was read.
//
//////////////////////////////////////////////////////////////////////////
void CFatInfoSectorCache::SetFats(uint32 uiFirstSector, uint32 uiSectors, uint8 uiCopies) noexcept
{
	muiFirstFatSector = uiFirstSector;
	muiFatSectors = uiSectors;
	muiLastFatSector = uiFirstSector;
	if (uiCopies > 1)
	{
		muiLastFatSector += uiSectors * (uiCopies - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFatCache CFatInfoSectorCache::ReadSector(uint32 uiInfoSector) noexcept
{
	CFatSectorCache*	pcCachedSector;
	SFatCache			sSectorCache;

	pcCachedSector = GetOrCacheSector(uiInfoSector);

	if (pcCachedSector != NULL)
	{
		sSectorCache.pvCachedSector = pcCachedSector->GetCache();
		sSectorCache.uiTimeStamp = (uint32)pcCachedSector->muiCreationStamp;
	}
	else
	{
		sSectorCache.pvCachedSector = NULL;
		sSectorCache.uiTimeStamp = 0xffffffff;
	}
	return sSectorCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::ValidateTimeStamp(SFatCache sSectorCache) noexcept
{
	CFatSectorCache* pcSectorCache;

	pcSectorCache = (CFatSectorCache*)RemapSinglePointer(sSectorCache.pvCachedSector, -((ptrdiff_t)sizeof(CFatSectorCache)));
	return (uint32)pcSectorCache->muiCreationStamp == sSectorCache.uiTimeStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFatSectorCache* CFatInfoSectorCache::AddNewCache(void) noexcept
{
	CFatSectorCache*	pcSectorCache;
	size				uiSize;

	uiSize = sizeof(CFatSectorCache) + muiSectorSize;
	pcSectorCache = (CFatSectorCache*)mllcCachedSectors.Add(uiSize);
	if (pcSectorCache == NULL)
	{
		return NULL;
	}

	memset(pcSectorCache, 0, uiSize);
	return pcSectorCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFatSectorCache* CFatInfoSectorCache::GetOrCacheSector(uint32 uiInfoSector) noexcept
{
	CFatSectorCache*	pcCachedSector;
	CFatSectorCache*	pcEmptySector;
	CFatSectorCache*	pcOldestUnlockedSector;
	uint64				uiOldestStamp;
	uint16				uiUnlockedCaches;
	bool				bSuccess;

	//Found (as most are): nothing else matters.
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiInfoSector == uiInfoSector)
		{
			return pcCachedSector;
		}
		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	//Not cached: an empty cache, else a new one, else the oldest unlocked one.
	pcEmptySector = NULL;
	pcOldestUnlockedSector = NULL;
	uiOldestStamp = 0xFFFFFFFFFFFFFFFF;
	uiUnlockedCaches = 0;
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if ((pcCachedSector->muiInfoSector == NO_SECTOR_CACHED) && (pcEmptySector == NULL))
		{
			pcEmptySector = pcCachedSector;
		}

		if (pcCachedSector->muiLocks == 0)
		{
			uiUnlockedCaches++;

			if (pcCachedSector->muiCreationStamp < uiOldestStamp)
			{
				pcOldestUnlockedSector = pcCachedSector;
				uiOldestStamp = pcCachedSector->muiCreationStamp;
			}
		}

		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	if (pcEmptySector)
	{
		return InitialiseCache(uiInfoSector, pcEmptySector);
	}

	if (uiUnlockedCaches < muiMinimumUnlockedCaches)
	{
		pcCachedSector = AddNewCache();
		if (pcCachedSector == NULL)
		{
			return NULL;
		}
		return InitialiseCache(uiInfoSector, pcCachedSector);
	}
	else
	{
		bSuccess = FlushCache(pcOldestUnlockedSector);
		if (!bSuccess)
		{
			return NULL;
		}
		return InitialiseCache(uiInfoSector, pcOldestUnlockedSector);
	}

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFatSectorCache* CFatInfoSectorCache::InitialiseCache(uint32 uiInfoSector, CFatSectorCache* pcCachedSector) noexcept
{
	void*	pvData;
	bool	bSuccess;

	muiCreationStamp++;
	pcCachedSector->Init(uiInfoSector, muiCreationStamp);
	pvData = pcCachedSector->GetCache();
	bSuccess = mpcDrive->Read(uiInfoSector, pvData);
	if (!bSuccess)
	{
		//Its bytes aren't the sector's: not found by the next read.
		pcCachedSector->muiInfoSector = NO_SECTOR_CACHED;
		return NULL;
	}
	else
	{
		return pcCachedSector;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::FlushCache(CFatSectorCache* pcCachedSector) noexcept
{
	void*	pvData;
	uint32	uiSector;

	if (!pcCachedSector->mbDirty)
	{
		return true;
	}

	pvData = pcCachedSector->GetCache();
	uiSector = pcCachedSector->muiInfoSector;
	for (;;)
	{
		if (!mpcDrive->Write(uiSector, pvData))
		{
			return false;
		}

		//The same sector of the FAT's next copy.
		if ((uiSector < muiFirstFatSector) || (uiSector >= muiLastFatSector))
		{
			break;
		}
		uiSector += muiFatSectors;
	}
	pcCachedSector->mbDirty = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatInfoSectorCache::Lock(SFatCache sSectorCache) noexcept
{
	CFatSectorCache*	pcCachedSector;

	pcCachedSector = (CFatSectorCache*)RemapSinglePointer(sSectorCache.pvCachedSector, -((ptrdiff_t) sizeof(CFatSectorCache)));
	pcCachedSector->Lock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::Unlock(SFatCache sSectorCache) noexcept
{
	CFatSectorCache* pcCachedSector;

	pcCachedSector = (CFatSectorCache*)RemapSinglePointer(sSectorCache.pvCachedSector, -((ptrdiff_t)sizeof(CFatSectorCache)));
	return pcCachedSector->Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::Unlock(uint32 uiSector) noexcept
{
	SFatCache			sSectorCache;
	CFatSectorCache*	pcCachedSector;

	sSectorCache = FindCachedSector(uiSector);
	if (sSectorCache.IsValid())
	{
		pcCachedSector = (CFatSectorCache*)RemapSinglePointer(sSectorCache.pvCachedSector, -((ptrdiff_t)sizeof(CFatSectorCache)));
		pcCachedSector->Unlock();
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFatCache CFatInfoSectorCache::FindCachedSector(uint32 uiInfoSector) noexcept
{
	CFatSectorCache*	pcCachedSector;
	SFatCache			sCachedSector;

	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiInfoSector == uiInfoSector)
		{
			sCachedSector.pvCachedSector = pcCachedSector->GetCache();
			sCachedSector.uiTimeStamp = (uint32)pcCachedSector->muiCreationStamp;
			return sCachedSector;
		}

		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}
	sCachedSector.pvCachedSector = NULL;
	sCachedSector.uiTimeStamp = 0xffffffff;
	return sCachedSector;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatInfoSectorCache::Dirty(SFatCache sSectorCache) noexcept
{
	CFatSectorCache* pcCachedSector;

	pcCachedSector = (CFatSectorCache*)RemapSinglePointer(sSectorCache.pvCachedSector, -((ptrdiff_t)sizeof(CFatSectorCache)));
	pcCachedSector->Dirty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatInfoSectorCache::Flush(void) noexcept
{
	CFatSectorCache*	pcCachedSector;
	bool				bSuccess;

	bSuccess = true;
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiInfoSector != NO_SECTOR_CACHED)
		{
			if (!FlushCache(pcCachedSector))
			{
				bSuccess = false;
			}
		}
		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	return bSuccess;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatInfoSectorCache::GetNumAllocatedSectors(void) noexcept
{
	return (uint16)mllcCachedSectors.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatInfoSectorCache::GetNumCachedSectors(void) noexcept
{
	CFatSectorCache*	pcCachedSector;
	uint16				uiCount;

	uiCount = 0;
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiInfoSector != NO_SECTOR_CACHED)
		{
			uiCount++;
		}
		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatInfoSectorCache::GetLockedCachedSectors(void) noexcept
{
	CFatSectorCache*	pcCachedSector;
	uint16				uiCount;

	uiCount = 0;
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		if (pcCachedSector->muiLocks > 0)
		{
			uiCount++;
		}
		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}

	return uiCount;
}


#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatInfoSectorCache::Dump(void) noexcept
{
	CFatSectorCache*	pcCachedSector;
	CChars				sz;

	sz.Init();
	pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetHead();
	while (pcCachedSector != NULL)
	{
		sz.Append("Sector: ");
		sz.Append(pcCachedSector->muiInfoSector);
		sz.AppendNewLine();

		sz.Append("Time:   ");
		sz.Append(pcCachedSector->muiCreationStamp);
		sz.AppendNewLine();

		sz.Append("Dirty:  ");
		sz.AppendBool(pcCachedSector->mbDirty);
		sz.AppendNewLine();

		sz.Append("Locks:  ");
		sz.Append(pcCachedSector->muiLocks);
		sz.AppendNewLine();
		sz.AppendNewLine();

		pcCachedSector = (CFatSectorCache*)mllcCachedSectors.GetNext(pcCachedSector);
	}
	sz.DumpKill();
}

