#include <stdlib.h>
#include <string.h>
#include "PointerFunctions.h"
#include "ArrayElementNotFound.h"
#include "IntegerHelper.h"
#include "FatClusterCache.h"


//The W65C816 has these in FatClusterCacheW65C816.asm.
#ifndef __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::Init(CFileDrive* pcDrive, size uiClusterSize, uint16 uiSectorSize, uint8* puiCache) noexcept
{
	muiClusterSize = uiClusterSize;
	muiSectorSize = uiSectorSize;
	muiSectorsPerCluster = (uint16)(muiClusterSize / muiSectorSize);

	//Sector sizes are powers of two (the volume checks): offsets are shifted and masked, not divided.
	muiSectorSizeShift = 0;
	while (((uint32)1 << muiSectorSizeShift) < muiSectorSize)
	{
		muiSectorSizeShift++;
	}
	mpcDrive = pcDrive;
	muiBytesForBits = (uint16)((muiSectorsPerCluster + 7) / 8);

	mbOwnCache = (puiCache == NULL);
	msCluster.pvCache = mbOwnCache ? (uint8*)malloc(uiClusterSize) : puiCache;
	msCluster.pbCachedSectors = (uint8*)malloc(muiBytesForBits);
	msCluster.pbDirtySectors = (uint8*)malloc(muiBytesForBits);
	if ((msCluster.pvCache == NULL) || (msCluster.pbCachedSectors == NULL) || (msCluster.pbDirtySectors == NULL))
	{
		Kill();
		return false;
	}
	memset(msCluster.pvCache, 0, muiClusterSize);
	memset(msCluster.pbCachedSectors, 0, muiBytesForBits);
	Invalidate(&msCluster);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatClusterCache::Kill(void) noexcept
{
	SafeFree(msCluster.pbDirtySectors);
	SafeFree(msCluster.pbCachedSectors);
	if (mbOwnCache)
	{
		SafeFree(msCluster.pvCache);
	}
	else
	{
		msCluster.pvCache = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sector of the byte before uiEnd (0 when uiEnd is 0).
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatClusterCache::LastSectorBefore(size uiEnd) noexcept
{
	return (uiEnd == 0) ? 0 : (uint16)((uiEnd - 1) >> muiSectorSizeShift);
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the cache the cluster's for a read or a write at uiOffset, what
// it held of another cluster written out first.  False if the offset
// isn't inside the cluster and no further than uiMaximumOffset, itself
// inside it, or if the other cluster couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::SelectCluster(uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, size uiMaximumOffset) noexcept
{
	if (uiOffset >= muiClusterSize)
	{
		return false;
	}
	if (uiOffset > uiMaximumOffset)
	{
		return false;
	}
	if (uiMaximumOffset > muiClusterSize)
	{
		return false;
	}

	if (uiCluster != msCluster.uiCluster)
	{
		if (!FlushAndInvalidate(&msCluster))
		{
			return false;
		}
		msCluster.uiCluster = uiCluster;
		msCluster.uiClusterFirstSector = uiClusterFirstSector;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::Read(uint8* puiDestination, uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, uint32* puiLength, size uiMaximumOffset) noexcept
{
	uint32	uiLength;
	uint16	uiFirstSectorIndex;
	uint16	uiLastSectorIndexInclusive;
	uint16	uiMaximumSector;
	size	iStart;
	size	iEnd;
	uint16	uiNumSectors;

	if (!SelectCluster(uiCluster, uiClusterFirstSector, uiOffset, uiMaximumOffset))
	{
		return false;
	}

	uiLength = *puiLength;
	if (uiLength > (uint32)(uiMaximumOffset - uiOffset))
	{
		uiLength = (uint32)(uiMaximumOffset - uiOffset);
	}

	uiFirstSectorIndex = (uint16)(uiOffset >> muiSectorSizeShift);
	uiMaximumSector = LastSectorBefore(uiMaximumOffset);

	if (uiFirstSectorIndex > uiMaximumSector)
	{
		return false;
	}
	if (uiLength == 0)
	{
		return true;
	}

	//Inside the cluster, as uiMaximumOffset is.
	uiLastSectorIndexInclusive = (uint16)((uiOffset + uiLength - 1) >> muiSectorSizeShift);

	for (;;)
	{
		iStart = FindNextClearBit(msCluster.pbCachedSectors, muiSectorsPerCluster, uiFirstSectorIndex);
		if ((iStart == ARRAY_ELEMENT_NOT_FOUND) || (iStart > uiLastSectorIndexInclusive))
		{
			break;
		}

		iEnd = FindNextSetBit(msCluster.pbCachedSectors, muiSectorsPerCluster, iStart);
		if ((iEnd == ARRAY_ELEMENT_NOT_FOUND) || (iEnd > uiLastSectorIndexInclusive))
		{
			iEnd = uiLastSectorIndexInclusive + 1;
		}

		uiNumSectors = (uint16)(iEnd - iStart);
		if (!mpcDrive->Read(msCluster.uiClusterFirstSector + iStart, uiNumSectors, &msCluster.pvCache[iStart << muiSectorSizeShift]))
		{
			return false;
		}
		SetBits(iStart, msCluster.pbCachedSectors, true, uiNumSectors);

		if (iEnd > uiLastSectorIndexInclusive)
		{
			break;
		}
	}

	memcpy(puiDestination, &msCluster.pvCache[uiOffset], uiLength);
	*puiLength -= uiLength;

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatClusterCache::WriteSector(uint16 uiSectorIndex, size uiOffset, uint8* puiSource, uint16 uiLength) noexcept
{
	memcpy(&msCluster.pvCache[uiOffset], puiSource, uiLength);
	SetCachedSector(uiSectorIndex, true);
	SetDirtySector(uiSectorIndex, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::Write(uint8* puiSource, uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, uint32* puiLength, size uiPreviousMaximumOffset) noexcept
{
	bool	bResult;
	uint32	uiLength;
	uint16	uiFirstSectorIndex;
	uint16	uiLastSectorIndexInclusive;
	uint16	i;
	uint16	uiPreviousMaximumSector;
	uint16	uiSectorLength;
	size	uiIndex;

	if (!SelectCluster(uiCluster, uiClusterFirstSector, uiOffset, uiPreviousMaximumOffset))
	{
		return false;
	}

	uiLength = *puiLength;
	if (uiLength > (uint32)(muiClusterSize - uiOffset))
	{
		uiLength = (uint32)(muiClusterSize - uiOffset);
	}
	if (uiLength == 0)
	{
		return true;
	}
	*puiLength -= uiLength;

	uiFirstSectorIndex = (uint16)(uiOffset >> muiSectorSizeShift);
	uiLastSectorIndexInclusive = (uint16)((uiOffset + uiLength - 1) >> muiSectorSizeShift);

	uiPreviousMaximumSector = LastSectorBefore(uiPreviousMaximumOffset);

	if (uiFirstSectorIndex <= uiPreviousMaximumSector)
	{
		//The first sector keeps what the write does not cover: before it, and after it when it ends in the same sector.
		if ((((uiOffset & (muiSectorSize - 1)) != 0) || ((uiFirstSectorIndex == uiLastSectorIndexInclusive) && (((uiOffset + uiLength) & (muiSectorSize - 1)) != 0))) && (!IsCached(uiFirstSectorIndex)))
		{
			bResult = CacheSector(&msCluster, uiFirstSectorIndex);
			if (!bResult)
			{
				return false;
			}
		}
	}

	uiSectorLength = (uint16)(muiSectorSize - (uiOffset & (muiSectorSize - 1)));
	if (uiSectorLength > uiLength)
	{
		uiSectorLength = uiLength;
	}

	uiIndex = 0;
	WriteSector(uiFirstSectorIndex, uiOffset, &puiSource[uiIndex], uiSectorLength);

	uiIndex += uiSectorLength;
	uiOffset += uiSectorLength;
	uiLength -= uiSectorLength;

	uiSectorLength = muiSectorSize;
	for (i = uiFirstSectorIndex + 1; i < uiLastSectorIndexInclusive; i++)
	{
		WriteSector(i, uiOffset, &puiSource[uiIndex], uiSectorLength);

		uiIndex += uiSectorLength;
		uiOffset += uiSectorLength;
		uiLength -= uiSectorLength;
	}

	if (uiFirstSectorIndex != uiLastSectorIndexInclusive)
	{
		if (uiLastSectorIndexInclusive <= uiPreviousMaximumSector)
		{
			if ((((uiOffset + uiLength) & (muiSectorSize - 1)) != 0) && (!IsCached(uiLastSectorIndexInclusive)))
			{
				bResult = CacheSector(&msCluster, uiLastSectorIndexInclusive);
				if (!bResult)
				{
					return false;
				}
			}
		}

		uiSectorLength = uiLength;
		WriteSector(uiLastSectorIndexInclusive, uiOffset, &puiSource[uiIndex], uiSectorLength);

		uiIndex += uiSectorLength;
		uiOffset += uiSectorLength;
		uiLength -= uiSectorLength;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::Flush(void) noexcept
{
	return Flush(&msCluster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::Flush(SClusterCache* psCluster) noexcept
{
	size	iFirstDirtySector;
	size	iLastDirtySector;
	bool	bDone;
	bool	bResult;

	if (psCluster->uiCluster == NO_CLUSTER_CACHED)
	{
		return true;
	}

	iFirstDirtySector = FindFirstSetBit(psCluster->pbDirtySectors, muiSectorsPerCluster);
	if (iFirstDirtySector == ARRAY_ELEMENT_NOT_FOUND)
	{
		return true;
	}

	bDone = false;
	for (;;)
	{
		iLastDirtySector = FindNextClearBit(psCluster->pbDirtySectors, muiSectorsPerCluster, iFirstDirtySector);
		if (iLastDirtySector == ARRAY_ELEMENT_NOT_FOUND)
		{
			iLastDirtySector = muiSectorsPerCluster;
			bDone = true;
		}

		bResult = mpcDrive->Write(psCluster->uiClusterFirstSector + (uint32)iFirstDirtySector, (uint32)(iLastDirtySector - iFirstDirtySector), &psCluster->pvCache[iFirstDirtySector << muiSectorSizeShift]);
		if (!bResult)
		{
			return false;
		}

		if (bDone)
		{
			break;
		}

		iFirstDirtySector = FindNextSetBit(psCluster->pbDirtySectors, muiSectorsPerCluster, iLastDirtySector);
		if (iFirstDirtySector == ARRAY_ELEMENT_NOT_FOUND)
		{
			break;
		}
	}
	memset(psCluster->pbDirtySectors, 0, muiBytesForBits);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::FlushAndInvalidate(SClusterCache* psCluster) noexcept
{
	//What the drive refused is kept, still changed: the next flush tries again.
	if (!Flush(psCluster))
	{
		return false;
	}

	Invalidate(psCluster);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::IsCached(uint32 uiSectorIndex) noexcept
{
	return GetBit(uiSectorIndex, msCluster.pbCachedSectors);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::CacheSector(SClusterCache* psCluster, uint32 uiSectorIndex) noexcept
{
	bool	bResult;

	bResult = mpcDrive->Read(psCluster->uiClusterFirstSector + uiSectorIndex, &psCluster->pvCache[uiSectorIndex << muiSectorSizeShift]);
	if (!bResult)
	{
		return false;
	}

	SetCachedSector(uiSectorIndex, true);
	SetDirtySector(uiSectorIndex, false);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatClusterCache::Clear(void) noexcept
{
	Invalidate(&msCluster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatClusterCache::Invalidate(SClusterCache* psCluster) noexcept
{
	uint16	i;

	psCluster->uiCluster = NO_CLUSTER_CACHED;

	//A sector that isn't cached is all 0 (Init clears them all), so only the cached ones are cleared.
	for (i = 0; i < muiSectorsPerCluster; i++)
	{
		if (GetBit(i, psCluster->pbCachedSectors))
		{
			memset(&psCluster->pvCache[i << muiSectorSizeShift], 0, muiSectorSize);
		}
	}
	memset(psCluster->pbCachedSectors, 0, muiBytesForBits);
	memset(psCluster->pbDirtySectors, 0, muiBytesForBits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8* CFatClusterCache::GetCache(void) const noexcept
{
	return msCluster.pvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::IsSectorDirty(uint16 uiSectorIndex) noexcept
{
	if (uiSectorIndex < muiSectorsPerCluster)
	{
		return GetBit(uiSectorIndex, msCluster.pbDirtySectors);
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::IsSectorCached(uint16 uiSectorIndex) noexcept
{
	if (uiSectorIndex < muiSectorsPerCluster)
	{
		return GetBit(uiSectorIndex, msCluster.pbCachedSectors);
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatClusterCache::GetSectorsPerCluster(void) const noexcept
{
	return muiSectorsPerCluster;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::SetCachedSector(size uiSectorIndex, bool bCached) noexcept
{
	if (uiSectorIndex < muiSectorsPerCluster)
	{
		SetBit(uiSectorIndex, msCluster.pbCachedSectors, bCached);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatClusterCache::SetDirtySector(size uiSectorIndex, bool bDirty) noexcept
{
	if (uiSectorIndex < muiSectorsPerCluster)
	{
		SetBit(uiSectorIndex, msCluster.pbDirtySectors, bDirty);
		return true;
	}
	else
	{
		return false;
	}
}
#endif // __W65C816_ASSEMBLY__

