## [`SFatRawDirectoryEntry`]

A FAT directory entry as it is on the drive: 32 bytes, a short or long name's.  A directory is a run of these, and
[`CFatVolume`] reads and writes them in place in its sector cache.  The struct is packed, so it can be laid over
a sector's bytes.

An entry is one of two kinds, told apart by its attributes byte, which is at the same place in both:

- A short name's entry (sFatRawCommon), which every file and directory has: the name, the attributes, the dates,
  the first cluster and the size.
- A long name's entry (sFatRawLongFileName), with the attributes [`FAT_ATTR_LONG_NAME`]: 13 characters of a long
  name.  A name's long entries come just before its short name's entry, the last part of the name first.

The first byte of an entry says whether there is one: 0 means no entry here or after it in the directory
([`CFatVolume::IsLastDirectoryEntry`]), and [`FAT_DELETED_ENTRY`] (0xE5) means a deleted entry, whose place can be
used again ([`CFatVolume::IsFreeDirectoryEntry`]).

The attribute bits are [`FAT_ATTR_READ_ONLY`], [`FAT_ATTR_HIDDEN`], [`FAT_ATTR_SYSTEM`], [`FAT_ATTR_VOLUME_ID`] (the
volume's label, in the root directory), [`FAT_ATTR_DIRECTORY`] and [`FAT_ATTR_ARCHIVE`].  The first four together
are [`FAT_ATTR_LONG_NAME`].  [`FatAttributeToString`] names an attributes byte by one of them, the first it finds
set, for printing.  A read-only file can't be opened to be written, or deleted ([`FAT_FILE_IS_READ_ONLY`]); it can be
renamed.

### [`SFatRawDirectoryEntry::sFatRawCommon`]

The entry as a short name's.  Its fields, in the entry's order:

- szShortName: the name, eight characters and three with no full stop, padded with spaces, in capitals.  A first
  byte of [`FAT_KANJI_SKIP_ENTRY`] (0x05) stands for a name that starts with 0xE5.
- uiAttributes: the attribute bits.
- uiReserved: [`FAT_LOWERCASE_BASENAME`] and [`FAT_LOWERCASE_EXTENSION`] say the name's eight characters, or its
  three, are to be shown in lower case.  The volume shows such a name so ([`CFatVolume::QueryNextEntry`]), and writes
  0 in the entries it makes, giving a lower case name long name entries.
- uiCreateTimeTenths: [`CFatVolume::InitialiseNewEntry`] writes 0, and a new directory's `.` and `..` get 0xC6
  ([`CFatVolume::InitialiseDottyDirectoryEntry`]).  Renaming copies it to the new entry; nothing else reads it.
- uiCreateTime, uiCreateDate: when the entry was made, as FAT packs them ([`FatEncodeDateTime`]).
- uiAccessDate: a date only.  It is the create date in a new entry, and [`CFatFile::Flush`] sets it to the modify
  date; reading a file doesn't change it.
- uiFirstClusterHighWord, uiFirstClusterLowWord: the first cluster of the file's or directory's contents, 0 for a
  file with none.  A FAT16 volume uses the low word only ([`GetFirstClusterFromFatEntry`]).
- uiModifyTime, uiModifyDate: when the file was last flushed after being opened to write.
- uiSize: the file's size in bytes, 0 for a directory.

### [`SFatRawDirectoryEntry::sFatRawLongFileName`]

The entry as a long name's.  Its fields, in the entry's order:

- uiSequence: which 13 characters of the name these are, from 1, with [`FAT_FIRST_LFN_ENTRY`] (0x40) set in the
  entry of the name's last part, which is the first on the drive.
- auiChars1, auiChars2, auiChars3: five, six and two characters, each 16 bits with its low byte first.  The name
  ends with a character of 0, and what is left of its last entry is filled with 0xFFFF.
- uiAttributes: [`FAT_ATTR_LONG_NAME`].
- uiType, uiFirstCluster: 0.
- uiChecksum: the checksum of the short name the long name belongs to ([`CFatVolume::FatLongEntryChecksum`]).  A
  long name is taken as an entry's only if every part has that entry's checksum.

[`CFatVolume::InitialiseParentEntry`] writes one, and [`CFatVolume::ProcessQueryLongFileNameEntry`] reads one.

### [`SFatRawDirectoryEntry::uEntry`]

The 32 bytes, as either kind of entry.  Read uEntry.sFatRawCommon.uiAttributes first: it is at the same offset in
both, and says which the entry is.

## [`SFatFileSystemInfo`]

A FAT32 volume's file system information sector, in the sector's order.  It is one whole sector, which the boot
sector names ([`CFatVolume::muiFileSystemInfoSector`]): a count of the volume's free clusters and where to look for
the next one, between three signatures.  A FAT16 volume has no such sector.

[`FatFormat`] writes it.  [`CFatVolume::InitialiseFat32FileSystemInfo`] reads it when the volume is mounted and
takes its two numbers if all three signatures are right.  [`CFatVolume::Unmount`] writes the volume's two numbers
and the three signatures back.  The fields are in the sector's order, so a count another formatter wrote is found.

The count is only as good as whoever wrote it last: [`CFatVolume::CountFreeClusters`] counts the FAT instead.

### [`SFatFileSystemInfo::uiLeadSignature`]

The first signature, [`FAT_FILE_SYSTEM_INFO_LEAD`] ("RRaA"), at byte 0.

### [`SFatFileSystemInfo::uiReserved1`]

480 bytes not used, zeros in a sector [`FatFormat`] wrote.

### [`SFatFileSystemInfo::uiStructSignature`]

The second signature, [`FAT_FILE_SYSTEM_INFO_STRUCT`] ("rrAa"), at byte 484.

### [`SFatFileSystemInfo::uiNumFreeClusters`]

How many of the volume's clusters are free, at byte 488, or 0xFFFFFFFF if not known.  Mounting takes it only if it
is less than the volume's clusters.  [`FatFormat`] writes the volume's clusters less one.

### [`SFatFileSystemInfo::uiNextFreeCluster`]

The cluster to start looking for a free one from, at byte 492.  [`FatFormat`] writes 3.  Unmounting writes the
volume's, which is 0xFFFFFFFF if no cluster was taken since a mount that found none.

### [`SFatFileSystemInfo::uiReserved2`]

12 bytes not used.

### [`SFatFileSystemInfo::uiTrailSignature`]

The third signature, [`FAT_FILE_SYSTEM_INFO_TRAIL`], at byte 508: its last two bytes are the 0x55 and 0xAA that
end a boot sector too.

## [`SFatPartitionEntry`]

One of the four partition entries in a partitioned drive's sector 0.  The table is at byte
[`FAT_PARTITION_TABLE_OFFSET`] of the sector, four entries of 16 bytes.

[`CFatVolume::FindBiosParameterBlock`] reads them when sector 0 isn't a volume's boot sector itself: it tries each
entry's first sector as a boot sector, skipping an entry that reaches past the drive's end.  It reads the first
sector and the count only, not the type or the status.  [`FatFormatPartitioned`] writes the first entry and leaves
the other three as zeros.

### [`SFatPartitionEntry::uiStatus`]

Whether the partition is the one to start the computer from.  [`FatFormatPartitioned`] writes 0, and nothing
reads it.

### [`SFatPartitionEntry::uiFirstCylinderHeadSectorSector`]

The partition's first sector as a cylinder, head and sector.  [`FatFormatPartitioned`] writes 0xFE, 0xFF, 0xFF,
which says it isn't given: the partition types it writes go by the two sector numbers below.  Nothing reads it.

### [`SFatPartitionEntry::uiPartitionType`]

What the partition holds: [`FAT_PARTITION_TYPE_FAT32_LBA`] (0x0C) or [`FAT_PARTITION_TYPE_FAT16_LBA`] (0x0E) as
[`FatFormatPartitioned`] writes it.  Mounting doesn't read it: a partition is a volume if its boot sector is one.

### [`SFatPartitionEntry::uiLastCylinderHeadSectorSector`]

The partition's last sector as a cylinder, head and sector: written 0xFE, 0xFF, 0xFF, and not read, as the first.

### [`SFatPartitionEntry::uiLBAFirstSector`]

The number of the partition's first sector on the drive, which is the volume's boot sector.  The volume keeps it
as its hidden sectors ([`CFatVolume::muiHiddenSectors`]) and adds it to every sector number of its own.

### [`SFatPartitionEntry::uiTotalSectors`]

How many sectors the partition has.  Mounting uses it only to skip a partition that would reach past the drive's
end.

## [`SFatBIOSParameterBlock`]

The start of a FAT volume's boot sector: its BIOS parameter block.  It says how the volume is laid out: the sizes
of a sector and a cluster, where the FATs and the clusters start, and how many of each there are.  The first 36
bytes are the same for FAT16 and FAT32, and what follows them is one of two layouts (uFatEx).

[`FatFormat`] fills one in and writes it.  [`CFatVolume::FindBiosParameterBlock`] copies it out of the boot sector
when a volume is mounted, and [`CFatVolume::InitialiseVolumeParametersFromBPB`] works the volume's numbers out
from it.  The volume keeps the copy ([`CFatVolume::msBPB`]) but reads nothing from it after mounting.

### [`SFatBIOSParameterBlock::uiJumpInstrustion`]

Three bytes of machine code that jump past the block, for a computer that starts from the volume.  [`FatFormat`]
writes 0xEB, 0x00, 0x90, and nothing reads them.

### [`SFatBIOSParameterBlock::szOEMName`]

Eight characters naming what formatted the volume: [`FatFormat`] writes "FAT32LIB".  Nothing reads it.

### [`SFatBIOSParameterBlock::uiBytsPerSector`]

How many bytes a sector holds.  Mounting refuses the volume if it is less than [`MIN_SECTOR_LENGTH`] or more than
[`MAX_SECTOR_LENGTH`], which are both 512, and doesn't take the sector as a boot sector if it is 0 or not a power of
two.

### [`SFatBIOSParameterBlock::uiSectorsPerCluster`]

How many sectors a cluster has.  Mounting doesn't take the sector as a boot sector if it is 0 or not a power of
two.

### [`SFatBIOSParameterBlock::uiReservedSectorCount`]

How many sectors come before the first FAT, the boot sector among them.

### [`SFatBIOSParameterBlock::uiNumFileAllocationTables`]

How many copies of the FAT the volume has.  [`FatFormat`] makes two.  The volume counts them all to find where the
clusters start.  It reads one of them, the first unless a FAT32 volume's uiExtendedFlags names another, and writes a
change to all of them unless those flags say only one is kept.

### [`SFatBIOSParameterBlock::uiRootEntryCount`]

How many entries a FAT16 volume's root directory has room for, which fixes how many sectors it takes before the
clusters.  It is 0 on a FAT32 volume, whose root directory is a chain of clusters.

### [`SFatBIOSParameterBlock::uiTotalSectorsFat16`]

How many sectors the volume has, if that fits in 16 bits; otherwise 0, and uiTotalSectorsFat32 has it.

### [`SFatBIOSParameterBlock::uiMediaType`]

The kind of drive.  The first byte of the FAT must be the same value, or mounting doesn't take the sector as a
boot sector.

### [`SFatBIOSParameterBlock::uiFATSzFat16`]

How many sectors one FAT takes on a FAT16 volume.  It is 0 on a FAT32 volume, where uFatEx.sFat32.uiFATSzFat32
has it.

### [`SFatBIOSParameterBlock::uiSectorsPerTrack`]

Sectors a track, for drives addressed by cylinder, head and sector.  [`FatFormat`] writes 0, and nothing reads
it.

### [`SFatBIOSParameterBlock::uiNumHeads`]

Heads, for the same.  [`FatFormat`] writes 1, and nothing reads it.

### [`SFatBIOSParameterBlock::uiNumHiddenSectors`]

How many sectors come before the volume on the drive.  [`FatFormat`] writes the volume's first sector here.
Mounting doesn't read it: it takes that number from the partition entry it found the volume through.

### [`SFatBIOSParameterBlock::uiTotalSectorsFat32`]

How many sectors the volume has, when uiTotalSectorsFat16 is 0.

### [`SFatBIOSParameterBlock::sFat16`]

What follows the common fields on a FAT16 volume: a drive number, a reserved byte, a boot signature (0x29 as
[`FatFormat`] writes it), the volume's ID (uiVolumeID, the time it was formatted), its label (szVolumeLabel, eleven
characters padded with spaces) and the name of the file system (szFileSystemType, "FAT     ").  The rest is
padding, to make this layout as long as sFat32.  Mounting reads the ID and the label.

### [`SFatBIOSParameterBlock::sFat32`]

What follows the common fields on a FAT32 volume:

- uiFATSzFat32: how many sectors one FAT takes.
- uiExtendedFlags: written 0.  Mounting reads from it whether only one FAT is kept ([`FAT32_ONE_FAT_WRITTEN`]) and
  which ([`FAT32_FAT_IN_USE`]).
- uiFileSystemVersion: written 0 and not read.
- uiRootCluster: the first cluster of the root directory.  [`FatFormat`] writes 3.
- uiFileSystemInformation: which sector of the volume is its information sector ([`SFatFileSystemInfo`]):
  [`FatFormat`] writes 1.
- uiBackupBootSector: which sector holds a copy of the boot sector: [`FatFormat`] writes 6, and writes the copy.
  Nothing reads the copy.
- auiReserved, uiDriverNumber, uiReserved1, uiBootSignature: as sFat16's.
- uiVolumeID, szVolumeLabel, szFileSystemType: the ID, the label and "FAT32   ".

### [`SFatBIOSParameterBlock::uFatEx`]

The bytes after the common fields, as FAT16's layout or FAT32's.  Which one applies isn't written in the block:
mounting works the volume's cluster count out from the common fields, and up to [`FAT16_MAX_CLUSTERS`] it is FAT16.
It reads uFatEx.sFat32's FAT size before it knows, if uiFATSzFat16 is 0.  It reads uFatEx.sFat32's information sector
whichever it is: on a FAT16 volume that is two bytes of the label, and nothing uses it.

## [`SFatDirectoryEntry`]

A directory entry found on a FAT volume: its name, its place, its raw entry.  It is what the volume answers a
look-up with, and what an open file keeps of itself: a copy of the entry's 32 bytes, the sector and offset they
came from, and the name, attributes and size ready to read.

Who fills one in:

- [`CFatVolume::GetFileEntry`], for a path.  A path that names nothing gets an empty szName and nothing else set,
  and the root directory gets an entry made up for it, named "ROOT", at sector 0.
- [`CFatVolume::FindFirstFATEntry`] and [`CFatVolume::FindNextFATEntry`], for each entry of a directory in turn:
  the one inside the [`SFatFileSystemQuery`].  The entry after the last has an empty szName.
- [`CFatVolume::CreateFATEntry`], for the entry it has just written.

Because it has the entry's place, a holder can change sRaw and copy it back over the entry in the sector cache.
[`CFatFile`] does that to write a file's size and dates, and [`CFatVolume::Delete`] and [`CFatVolume::Rename`] to
mark an entry deleted.  Nothing checks that the entry on the drive is still the one that was copied.

[`GetFirstClusterFromFatEntry`] returns a raw entry's first cluster, both words on a FAT32
volume and the low word on FAT16.

### [`SFatDirectoryEntry::szName`]

The entry's name, ending in a 0, or empty when there is no entry.  What name it is depends on who filled it in:

- [`CFatVolume::GetFileEntry`] gives the short name, as `NAME.EXT`, even when the entry was found by its long
  name.
- A directory listing gives the long name if the entry has one, and the short name as `NAME.EXT` otherwise.
- [`CFatVolume::CreateFATEntry`] gives the name it was asked to make.

It is unsigned bytes: the header says that making it char broke something through sign extension, and not what.

### [`SFatDirectoryEntry::uiAttributes`]

The entry's attribute bits ([`FAT_ATTR_DIRECTORY`] and the rest), copied from the raw entry.

### [`SFatDirectoryEntry::uiSize`]

The file's size in bytes, copied from the raw entry when it was read.  An open file's size is
[`SFatFile::uiFileSize`], not this.

### [`SFatDirectoryEntry::uiSectorAddress`]

The number of the drive's sector that the entry is in.  For a name with long name entries it is the short name's
entry, the last of them.  It is 0 in the entry made up for the root directory, which is how
[`CFatVolume::RemoveDirectory`] knows the root.

### [`SFatDirectoryEntry::uiSectorOffset`]

Where the entry starts in that sector, in bytes.

### [`SFatDirectoryEntry::sRaw`]

A copy of the entry's 32 bytes.  The first cluster and the dates are read from here.

### [`SFatDirectoryEntry::GetCreateTime`]

Returns when the entry was made, decoded from sRaw's create date and time ([`FatDecodeDateTime`]).  The three
times are decoded only when asked for, because the decoding is slow on the HCP65's processors.

- Returns: the time in seconds, read as this computer's local time.

### [`SFatDirectoryEntry::GetModifyTime`]

Returns when the file was last changed, decoded from sRaw's modify date and time.

- Returns: the time in seconds, read as this computer's local time.

### [`SFatDirectoryEntry::GetAccessTime`]

Returns the entry's access date, decoded from sRaw.  FAT keeps no time of day for it, so it is midnight.

- Returns: the time in seconds, read as this computer's local time.

## [`SFatQueryState`]

Holds the internal state of a directory query.  A query is one walk along a directory's entries, and this is where
the walk has got to: the cluster and sector it is in, the entry it is at, the long name gathered for that entry,
and the sectors it has locked in the volume's sector cache.

[`CFatVolume`] does all the walking: [`CFatVolume::QueryFirstEntry`] starts a walk at a directory's first entry and
[`CFatVolume::QueryNextEntry`] moves it to the next entry that is wanted.  The struct's own methods only keep the
list of locked sectors.  It is driven so:

1. Init, once.
2. QueryFirstEntry, then QueryNextEntry until the entry it is at has a first byte of 0.
3. Kill, with the volume's sector cache, which unlocks what the walk still holds.

The walk reads each directory sector through the sector cache and locks it, so the entry it points at stays in
memory, and unlocks the sector it has left once it has the next.  A walk so holds one sector, and two while it moves
between them.  Starting another walk with the same query, as [`CFatVolume::GetFileEntry`] does for each part of a
path, unlocks the last one's.  The list has room for [`FAT_MAX_SECTOR_QUERY_LOCKS`] (32).

A query used on its own is for the volume's own searches.  A caller listing a directory uses an
[`SFatFileSystemQuery`], which has one inside it.

### [`SFatQueryState::uiAttributes`]

Which entries the walk stops at.  A hidden entry, a system entry and the volume's label are each passed over unless
their own bit is set here ([`FAT_ATTR_HIDDEN`], [`FAT_ATTR_SYSTEM`], [`FAT_ATTR_VOLUME_ID`]).
[`FAT_ATTR_ANY_FILE`] has the first two, for every file and directory.  With exactly [`FAT_ATTR_LONG_NAME`], the walk
stops at long name entries too: [`CFatVolume::DeleteLongNameEntries`] finds them that way.  Deleted entries are always
passed over.

### [`SFatQueryState::uiCurrentSector`]

Which of the directory's sectors the walk is in, counted from 0 at its first, through all its clusters.  Its remainder
by the sectors in a cluster is the sector's place in the current cluster.  It is also how a walk knows when it has seen
as much as a directory can have ([`CFatVolume::FindNextRawDirectoryEntrySectorInCluster`]).

### [`SFatQueryState::uiCurrentCluster`]

The cluster of the directory that the walk is in.  It is 0 in a FAT16 volume's root directory
([`CFatVolume::IsRootDirectoryCluster`]).

### [`SFatQueryState::psCurrentEntryRaw`]

The entry the walk is at.  It points into the sector cache's bytes for the current sector, or at sEndEntry once
the walk has gone past the directory's last sector.

### [`SFatQueryState::psFirstEntryRaw`]

The first entry of the current sector.  The current entry's offset in its sector is the distance from here.

### [`SFatQueryState::auiLongFilename`]

The long name of the entry the walk is at, as 16-bit characters ending in a 0, gathered from the long name entries
before it.  Its first character is 0 if the entry has no long name, or the entries before it weren't all its own.

### [`SFatQueryState::uiSequence`]

The sequence number of the long name entry last taken, while a long name is being gathered: the next one must be
one less.  It is 0 when none is.  The long name is kept for a short name's entry only if this got down to 1.

### [`SFatQueryState::uiChecksum`]

The checksum the long name entries being gathered carry.  An entry with another checksum drops what was gathered,
and the long name is kept only if the short name's own checksum matches it.

### [`SFatQueryState::sBuffer`]

The sector cache's handle for the current sector ([`SFatCache`]): its bytes and the stamp of the read.  The walk
asks [`CFatVolume::ValidateFatCache`] whether the handle is still good before it moves on.

### [`SFatQueryState::uiLockedSectors`]

The numbers of the sectors this query has locked in the sector cache, 0xffffffff in a place not used.  Lock fills
a place, Unlock empties one, and Kill unlocks every sector still listed.

### [`SFatQueryState::sEndEntry`]

An entry of all zeros, which the walk points at once it is past the directory's last sector
([`CFatVolume::EndQuery`]).  So a caller sees the same end, a first byte of 0, whether the directory ended on an
unused entry or filled its last sector.

### [`SFatQueryState::Init`]

Sets every field to zero and empties the list of locked sectors.  Call it before the first query, and not on a
query that still holds locks: it forgets them without unlocking.

### [`SFatQueryState::Kill`]

Unlocks, in pcCache, every sector still in the list, and empties the list.  The query can be used again after it.

- `pcCache`: the volume's sector cache ([`CFatVolume::GetSectorCache`]).
- Returns: false if the cache no longer held one of the sectors.

### [`SFatQueryState::Lock`]

Records uiSector in the list of locked sectors.  It doesn't lock anything itself: the volume has just locked the
sector by reading it ([`CFatVolume::ReadSector`]).

- Returns: false if the list is full, 32 sectors.  The sector then stays locked in the cache with nothing to
  unlock it.

### [`SFatQueryState::Unlock`]

Takes uiSector out of the list and unlocks it in pcCache.  The walk calls it for the sector it has just left.

- Returns: false if the sector isn't in the list, or the cache no longer holds it.

## [`SFatFileSystemQuery`]

Holds the state of a directory query.  It is what a caller listing a directory keeps between calls: the walk's
state ([`SFatQueryState`]) and the entry the walk is at, filled in for reading.

It is driven so:

1. Init.
2. [`CFatVolume::FindFirstFATEntry`] with the directory's path and the attributes wanted, then
   [`CFatVolume::FindNextFATEntry`] for each entry after.  Each returns a pointer to sCurrentEntry.  The entry after
   the last has an empty name.
3. Kill, with the volume's sector cache.  A query that isn't killed leaves a directory sector locked in the
   cache, and [`CFatVolume::Unmount`] then returns [`FAT_NO_CACHE_LOCK`].

HCP65's kernal lists a directory for a program this way, and [`FatDebug.h`]'s functions print a volume's names
with it.

### [`SFatFileSystemQuery::sCurrentEntry`]

The entry the walk is at: its name (the long one if it has one), attributes, size, place and raw bytes.
FindFirstFATEntry and FindNextFATEntry fill it in again each call, so a caller that wants to keep an entry copies
it.

### [`SFatFileSystemQuery::sQuery`]

The walk's state.

### [`SFatFileSystemQuery::Init`]

Sets sCurrentEntry to zeros and initialises sQuery.

### [`SFatFileSystemQuery::Kill`]

Unlocks the sectors the walk still holds, by killing sQuery.

- `pcCache`: the volume's sector cache ([`CFatVolume::GetSectorCache`]).
