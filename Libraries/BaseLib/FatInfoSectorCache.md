## [`SFatCache`]

A cached sector's bytes, and the stamp of the read that put them there.  [`CFatInfoSectorCache::ReadSector`] hands one
out, and [`CFatVolume`] passes it back to the cache to lock, unlock or mark the sector changed.  It is a small value,
copied freely: it points into the cache, it doesn't own anything.

The bytes stay where they are while the cache lives, but the slot they are in can be given to another sector when the
cache needs room, unless the sector is locked.  The stamp says whether that has happened:
[`CFatInfoSectorCache::ValidateTimeStamp`] compares it with the slot's ([`CFatVolume::ValidateFatCache`] asks it).

Its three methods are written in the header, so the compilers inline them.  The W65C816's FAT assembly has no copies of
them.

### [`SFatCache::pvCachedSector`]

The sector's bytes in the cache, or NULL if the sector couldn't be read.  The slot's [`CFatSectorCache`] is just
before it in memory, which is how the cache finds the slot from an SFatCache.

### [`SFatCache::uiTimeStamp`]

The low 32 bits of the slot's stamp when the sector was read into it ([`CFatSectorCache::muiCreationStamp`]), or
0xffffffff with a NULL pvCachedSector.

### [`SFatCache::Clear`]

Makes it name no sector: pvCachedSector NULL and uiTimeStamp 0xffffffff, as a failed read returns.

### [`SFatCache::Get`]

Returns the sector's bytes as uint8s.

### [`SFatCache::IsValid`]

Whether it names a sector: pvCachedSector isn't NULL.  It doesn't check the stamp; ValidateTimeStamp does.

## [`CFatSectorCache`]

One slot of a FAT sector cache: a sector's number and state, its bytes after it.  [`CFatInfoSectorCache::AddNewCache`]
allocates a slot and the sector's bytes as one block, so the bytes start straight after the CFatSectorCache
(GetCache).  The slot keeps which sector it holds, when it was read, how many times it is locked, and whether its
bytes have changed since they were read or last written.

The W65C816 runs its own assembly of these methods (FatInfoSectorCacheW65C816.asm), which reaches the fields at the
offsets in FatW65C816.inc; HCP65's TestFatW65C816Layout checks those offsets against the class.

### [`CFatSectorCache::muiCreationStamp`]

When the slot's sector was read: the cache's count of reads ([`CFatInfoSectorCache::muiCreationStamp`]) at that read.
Init sets it.  The cache gives the slot with the lowest stamp among the unlocked ones to the next sector it needs room
for, and an [`SFatCache`] keeps its low 32 bits to check the slot still holds its sector.

### [`CFatSectorCache::muiInfoSector`]

The number of the sector on the drive that the slot holds.  Init sets it.  It is NO_SECTOR_CACHED in an
empty slot, which is one whose sector the drive couldn't read.

### [`CFatSectorCache::muiLocks`]

How many times the slot is locked.  The cache never gives a locked slot to another sector.  Lock adds one, Unlock
takes one off, Init sets it to 0.

### [`CFatSectorCache::mbDirty`]

Whether the slot's bytes have changed and not been written to the drive.  Dirty sets it; Init and
[`CFatInfoSectorCache::FlushCache`], once it has written the bytes, clear it.

### [`CFatSectorCache::Init`]

Initialises the slot for sector uiInfoSector, read at uiCreationStamp: unlocked and unchanged.  It doesn't touch the
bytes; [`CFatInfoSectorCache::InitialiseCache`] reads them after it.

### [`CFatSectorCache::GetCache`]

Returns the sector's bytes: the memory straight after the slot.

### [`CFatSectorCache::Lock`]

Adds a lock, so the cache keeps the sector in this slot.

### [`CFatSectorCache::Unlock`]

Takes a lock off.

- Returns: false if the slot wasn't locked.

### [`CFatSectorCache::Dirty`]

Marks the bytes as changed, so a flush writes them to the drive.

## [`CFatInfoSectorCache`]

A FAT volume's cache of its own sectors: the FAT, directories and boot sectors.  [`CFatVolume`] reads every such
sector through it: the partition table and boot sector when it mounts, the file system information sector, the FAT's
sectors and the directories' entries.  Files' contents don't go through it; each open file has a cluster cache
([`CFatClusterCache`]).

How it is driven:

- [`CFatVolume::Mount`] calls Init with the volume's drive and a minimum of 3 unlocked slots.
- The volume reads a sector with ReadSector, changes its bytes in place, and marks it changed with Dirty.  It locks a
  sector it must keep in place, as a directory search does with the sector it is reading, and unlocks it after.
- [`CFatVolume::Flush`] calls Flush, which writes every changed sector to the drive.  The HCP65's kernal flushes the
  volume after each call that changes a card.
- [`CFatVolume::Unmount`] flushes and then calls Kill.  Kill doesn't flush: what was changed and not flushed is lost.

The slots are a linked list ([`CLinkedListBlock`]), searched from the start for every read.  When a sector isn't in
it, ReadSector finds a slot for it (GetOrCacheSector):

- It takes an empty slot, one whose sector the drive couldn't read, if there is one.
- Otherwise, if fewer slots than the minimum are unlocked, it adds a slot.  So the cache grows by one for each slot
  locked past that and never shrinks until Kill.  The kernal's design page measured a card's at three unlocked slots and
  those a directory listing locks.
- Otherwise it takes the unlocked slot read the longest ago, writing its bytes to the drive first if they changed.
  That is the slot filled first, not the one used least lately: a sector found in the cache often still goes before
  one read once since.

If the drive can't read a sector, ReadSector returns an empty [`SFatCache`] and the slot is marked empty, so the next
ReadSector of that sector asks the drive again.

**Copies of the FAT.**  A volume usually has two FATs, the second there for when the first is damaged.  The cache is
told where they are (SetFats), and writes a changed sector of the first to the same place in each of the others.

The W65C816 runs its own assembly of everything but Dump (FatInfoSectorCacheW65C816.asm), which reaches the fields at
the offsets in FatW65C816.inc.

### [`CFatInfoSectorCache::mllcCachedSectors`]

The slots, each a [`CFatSectorCache`] followed by a sector's bytes.  Init initialises it, AddNewCache adds to it, and
Kill frees it with every slot.

### [`CFatInfoSectorCache::muiSectorSize`]

How many bytes a sector holds, taken from the drive by Init: the size of each slot's bytes.

### [`CFatInfoSectorCache::muiMinimumUnlockedCaches`]

How many unlocked slots the cache keeps before it reuses one: GetOrCacheSector adds a slot while fewer than this are
unlocked.  Init sets it.  With 0 and no slots, GetOrCacheSector would flush and reuse a slot it doesn't have (a NULL
one); [`CFatVolume`] gives 3.

### [`CFatInfoSectorCache::muiCaches`]

Init sets it to 0, and nothing reads it or changes it: it is unused.  The W65C816's FatW65C816.inc has its offset, so
taking it out changes that file too.

### [`CFatInfoSectorCache::mpcDrive`]

The drive the sectors are read from and written to.  Init sets it; the cache doesn't own it.

### [`CFatInfoSectorCache::muiCreationStamp`]

How many sectors the cache has read into slots.  InitialiseCache adds one and stamps the slot with it, so a slot's
stamp says how long ago its sector was read.

### [`CFatInfoSectorCache::muiFirstFatSector`]

The first sector of the first FAT.  SetFats sets it.

### [`CFatInfoSectorCache::muiFatSectors`]

How many sectors each FAT has, which is how far a sector of one is from the same sector of the next.

### [`CFatInfoSectorCache::muiLastFatSector`]

The first sector of the last FAT.  A sector from muiFirstFatSector up to it has a copy further on.  With one FAT, or
none, it is muiFirstFatSector and no sector has.

### [`CFatInfoSectorCache::Init`]

Initialises the cache empty, for pcDrive's sectors, keeping at least uiMinimumUnlockedCaches unlocked slots.  It is
told of no FATs, so a sector is written only where it was read.

- `uiMinimumUnlockedCaches`: how many unlocked slots to have before reusing one; it must be at least 1.

### [`CFatInfoSectorCache::Kill`]

Frees every slot.  It doesn't write changed sectors: flush first.

- Returns: false if any slot was still locked, which [`CFatVolume::Unmount`] reports as FAT_NO_CACHE_LOCK.

### [`CFatInfoSectorCache::SetFats`]

Sets where the volume's FATs are, so that a change to the first is written to all of them.  [`CFatVolume::Mount`]
calls it once it knows.

- `uiFirstSector`: the first sector of the first FAT.
- `uiSectors`: how many sectors each has.
- `uiCopies`: how many there are to write.  With 1, or 0, a sector is written only where it was read.

### [`CFatInfoSectorCache::ReadSector`]

Returns sector uiInfoSector's bytes, reading them from the drive into a slot if no slot holds them.  It doesn't lock
the slot; [`CFatVolume::ReadSector`] locks it when asked to.

- Returns: the slot's bytes and stamp; an empty [`SFatCache`] if the sector couldn't be read or a changed slot
  couldn't be written to make room.

### [`CFatInfoSectorCache::Lock`]

Locks the slot sSectorCache's bytes are in, so the cache doesn't give it to another sector. sSectorCache must name a
sector.

### [`CFatInfoSectorCache::Unlock`]

Takes a lock off a slot.  Unlock(sSectorCache) finds the slot from the bytes; Unlock(uiSector) looks for the slot
holding that sector (a directory query unlocks the sectors it locked this way, in FatCommon.cpp).

- Returns: Unlock(sSectorCache) false if the slot wasn't locked; Unlock(uiSector) false if no slot holds the sector,
  and true if one does, locked or not.

### [`CFatInfoSectorCache::GetNumAllocatedSectors`]

How many slots there are.  Only tests call it, to check that Kill freed the slots.

### [`CFatInfoSectorCache::GetNumCachedSectors`]

How many slots hold a sector: those whose sector isn't NO_SECTOR_CACHED.  Nothing calls it.

### [`CFatInfoSectorCache::GetLockedCachedSectors`]

How many slots are locked.  TestFat16 checks with it that looking up a file's entry leaves no sector locked.

### [`CFatInfoSectorCache::Dirty`]

Marks the slot sSectorCache's bytes are in as changed, so Flush writes it.

### [`CFatInfoSectorCache::Flush`]

Writes every changed slot's bytes to the drive and marks them unchanged.  It goes on past a slot that fails.

- Returns: false if any slot couldn't be written.

### [`CFatInfoSectorCache::ValidateTimeStamp`]

Whether sSectorCache's slot still holds the read it came from: its stamp matches the slot's. sSectorCache must name a
sector.

### [`CFatInfoSectorCache::Dump`]

Prints each slot's sector, stamp, whether it changed, and its locks.  Nothing calls it: it is for debugging.

### [`CFatInfoSectorCache::AddNewCache`]

Adds a slot at the end of the list, with room for a sector's bytes, all zeros.

- Returns: the new slot; NULL if there was no memory for it.

### [`CFatInfoSectorCache::GetOrCacheSector`]

Returns the slot holding sector uiInfoSector, giving it one and reading it in if none does.  The slot is chosen as the
class's section says: an empty slot if there is one, else a new one while fewer than the minimum are unlocked,
else the unlocked one read the longest ago, flushed first.

- Returns: the slot; NULL if there was no memory for a new one, the old slot couldn't be written or the sector couldn't
  be read.

### [`CFatInfoSectorCache::InitialiseCache`]

Gives pcCachedSector to sector uiInfoSector: stamps it with the next count, marks it unlocked and unchanged, and reads
the sector's bytes into it from the drive.

- Returns: the slot; NULL if the drive couldn't read the sector, with the slot marked empty (NO_SECTOR_CACHED).

### [`CFatInfoSectorCache::FlushCache`]

Writes pcCachedSector's bytes to the drive if they changed, and marks them unchanged.  A sector of the first FAT is
written to the same place in every copy after it (SetFats).

- Returns: false if the drive couldn't write them to every place, with the slot still marked changed.

### [`CFatInfoSectorCache::FindCachedSector`]

Looks for the slot holding sector uiInfoSector, without reading anything.

- Returns: its bytes and stamp; an empty [`SFatCache`] if no slot holds it.
