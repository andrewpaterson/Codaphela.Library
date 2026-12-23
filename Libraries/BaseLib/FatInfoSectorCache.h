#ifndef __FAT_INFO_SECTOR_CACHE__
#define __FAT_INFO_SECTOR_CACHE__
#include "PrimitiveTypes.h"
#include "LinkedListBlock.h"
#include "FileDrive.h"


#define	NO_SECTOR_CACHED	0xffffffff


//A cached sector's bytes, and the stamp of the read that put them there.
struct SFatCache
{
	void*	pvCachedSector;
	uint32	uiTimeStamp;

	//Inline: the compilers inline them where they are used (the W65C816's FAT assembly has no copies).
	void	Clear(void) { pvCachedSector = NULL; uiTimeStamp = 0xffffffff; }
	uint8*	Get(void) { return (uint8*)pvCachedSector; }
	bool	IsValid(void) const { return pvCachedSector != NULL; }
};


//One slot of a FAT sector cache: a sector's number and state, its bytes after it.
class CFatSectorCache
{
public:
	uint64	muiCreationStamp;
	uint32	muiInfoSector;
	uint16	muiLocks;
	bool	mbDirty;

	void	Init(uint32 uiInfoSector, uint64 uiCreationStamp) noexcept;
	void*	GetCache(void) const noexcept;
	void	Lock(void) noexcept;
	bool	Unlock(void) noexcept;
	void	Dirty(void) noexcept;
};


//A FAT volume's cache of its own sectors: the FAT, directories and boot sectors.
//Design page: Docs/libraries/baselib/fat.md
class CFatInfoSectorCache
{
protected:
	CLinkedListBlock	mllcCachedSectors;
	uint16				muiSectorSize;
	uint16				muiMinimumUnlockedCaches;
	uint16				muiCaches;

	CFileDrive*			mpcDrive;
	uint64				muiCreationStamp;

	//The FAT's copies: a sector of one before the last is written to those after it too.
	uint32				muiFirstFatSector;
	uint32				muiFatSectors;
	uint32				muiLastFatSector;		//The last copy's first sector.

public:
	void				Init(CFileDrive* pcDrive, uint16 uiMinimumUnlockedCaches) noexcept;
	bool				Kill(void) noexcept;
	void				SetFats(uint32 uiFirstSector, uint32 uiSectors, uint8 uiCopies) noexcept;
	SFatCache			ReadSector(uint32 uiInfoSector) noexcept;
	void				Lock(SFatCache sSectorCache) noexcept;
	bool				Unlock(SFatCache sSectorCache) noexcept;
	bool				Unlock(uint32 uiSector) noexcept;
	uint16				GetNumAllocatedSectors(void) noexcept;
	uint16				GetNumCachedSectors(void) noexcept;
	uint16				GetLockedCachedSectors(void) noexcept;
	void				Dirty(SFatCache sSectorCache) noexcept;
	bool				Flush(void) noexcept;
	bool				ValidateTimeStamp(SFatCache sSectorCache) noexcept;
	void				Dump(void) noexcept;

protected:
	CFatSectorCache*	AddNewCache(void) noexcept;
	CFatSectorCache*	GetOrCacheSector(uint32 uiInfoSector) noexcept;
	CFatSectorCache*	InitialiseCache(uint32 uiInfoSector, CFatSectorCache* pcCachedSector) noexcept;
	bool				FlushCache(CFatSectorCache* pcCachedSector) noexcept;
	SFatCache			FindCachedSector(uint32 uiInfoSector) noexcept;
};


#endif // __FAT_INFO_SECTOR_CACHE__

