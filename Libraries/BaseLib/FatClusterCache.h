#ifndef __FAT_CLUSTER_CACHE_H__
#define __FAT_CLUSTER_CACHE_H__
#include "PrimitiveTypes.h"
#include "FileDrive.h"


#define	NO_CLUSTER_CACHED	0xffffffff


//The cluster a FAT cluster cache holds: its number, bytes and sector flags.
struct SClusterCache
{
	uint32	uiCluster;
	uint32	uiClusterFirstSector;
	uint8*	pvCache;
	uint8*	pbCachedSectors;	//1 bit per sector.
	uint8*	pbDirtySectors;		//1 bit per sector.
};


//An open FAT file's cache of the one cluster it is reading or writing.
//Design page: Docs/libraries/baselib/fat.md
class CFatClusterCache
{
protected:
	SClusterCache	msCluster;

	size			muiClusterSize;
	uint16			muiSectorSize;
	uint16			muiSectorsPerCluster;
	uint16			muiBytesForBits;		//How many bytes a bit a sector takes.
	uint16			muiSectorSizeShift;		//muiSectorSize is 1 << muiSectorSizeShift.

	CFileDrive*		mpcDrive;
	bool			mbOwnCache;				//Init malloc'ed msCluster.pvCache, so Kill frees it.

public:
	//puiCache is the cluster's buffer (uiClusterSize bytes the caller keeps until Kill), or NULL to malloc it: the
	//HCP65 kernal gives its open files buffers in main memory.  Offsets are a size: a cluster can be 64KB, though not
	//where a size is 16 bits.
	bool	Init(CFileDrive* pcDrive, size uiClusterSize, uint16 uiSectorSize, uint8* puiCache = NULL) noexcept;
	void	Kill(void) noexcept;

	bool	Read(uint8* puiDestination, uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, uint32* puiLength, size uiMaximumOffset) noexcept;
	bool	Write(uint8* puiSource, uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, uint32* puiLength, size uiPreviousMaximumOffset) noexcept;
	bool	Flush(void) noexcept;

	void	Clear(void) noexcept;
	uint8*	GetCache(void) const noexcept;

	bool	IsSectorDirty(uint16 uiSectorIndex) noexcept;
	bool	IsSectorCached(uint16 uiSectorIndex) noexcept;

	uint16	GetSectorsPerCluster(void) const noexcept;

protected:
	void	Invalidate(SClusterCache* psCluster) noexcept;
	bool	Flush(SClusterCache* psCluster) noexcept;
	bool	FlushAndInvalidate(SClusterCache* psCluster) noexcept;
	bool	IsCached(uint32 uiSectorIndex) noexcept;
	uint16	LastSectorBefore(size uiEnd) noexcept;
	bool	SelectCluster(uint32 uiCluster, uint32 uiClusterFirstSector, size uiOffset, size uiMaximumOffset) noexcept;
	bool	CacheSector(SClusterCache* psCluster, uint32 uiSectorIndex) noexcept;

	void	WriteSector(uint16 uiSectorIndex, size uiOffset, uint8* puiSource, uint16 uiLength) noexcept;
	bool	SetCachedSector(size uiSectorIndex, bool bCached) noexcept;
	bool	SetDirtySector(size uiSectorIndex, bool bDirty) noexcept;
};


#endif // __FAT_CLUSTER_CACHE_H__

