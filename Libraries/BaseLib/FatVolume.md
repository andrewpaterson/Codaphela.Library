## [`CFatVolume`]

A mounted FAT16 or FAT32 volume: its layout, its FAT and its directories.  It stands between a drive of sectors
([`CFileDrive`]) and the files on it ([`CFatFile`]).  Mount reads the volume's boot sector and works its layout out.
After that the volume finds, makes, renames and deletes directory entries by their paths, lists directories, and
keeps the FAT: it follows a chain of clusters, takes free clusters for a file or directory, and frees a chain.  It
doesn't read or write a file's contents; a [`CFatFile`] does, through the volume.

It is driven so:

1. Mount, with the drive.  There is no Init: Mount initialises everything.  After a Mount that failed call Unmount
   all the same, which frees the sector cache Mount made.
2. Files are opened with [`CFatFile`] objects given the volume.  CreateDirectory, RemoveDirectory, Delete and Rename
   change the directories.  FindFirstFATEntry and FindNextFATEntry list a directory, with an
   [`SFatFileSystemQuery`], and GetFileEntry looks one path up.
3. Flush writes the changed sectors to the drive.
4. Unmount, after every file is closed and every query killed, writes them too and frees the volume's memory.

Every sector number the volume keeps is the drive's.  A volume in a partition starts at the partition's first
sector, which the volume keeps as its hidden sectors; one on a drive with no partitions starts at sector 0.  From
there the volume has, in order:

- The reserved sectors.  The first is the boot sector, which starts with the BIOS parameter block
  ([`SFatBIOSParameterBlock`]).  A FAT32 volume has its information sector here too ([`SFatFileSystemInfo`]).
- The FATs, one after another: usually two copies.
- On FAT16 only, the root directory, a fixed run of sectors.
- The clusters, each the same number of sectors, numbered from 2.

The FAT has an entry a cluster, two bytes on FAT16 and four on FAT32, of which 28 bits are used.  An entry of 0
says the cluster is free.  Otherwise it is the number of the next cluster of the same file or directory, or an end
of chain mark for the last one.  A file's directory entry has its first cluster, and the FAT has the rest.

Which of the two a volume is follows from how many clusters it has: up to [`FAT16_MAX_CLUSTERS`] it is FAT16, and
more is FAT32.  One with [`FAT12_MAX_CLUSTERS`] or fewer would be FAT12, and isn't mounted.

A directory is a run of 32-byte entries ([`SFatRawDirectoryEntry`]) in a chain of clusters, or for a FAT16 root in
its fixed sectors.  A name that is eight characters and three in capitals takes one entry.  Any other name takes
long name entries as well, 13 characters each, and gets a short name made up for it with a `~` and a number.

A path's parts are separated by backslashes, and the path starts with one.  Names are found whatever their case, by
their long name or their short one.  A name is at most [`FAT_MAX_FILENAME`] characters and a path [`FAT_MAX_PATH`].
Characters are bytes: a long name's 16-bit characters are a byte widened, not Unicode.

Everything the volume reads or changes of the FAT and the directories goes through its sector cache
([`CFatInfoSectorCache`]), which holds three sectors and more while sectors are locked.  A changed sector reaches
the drive when the cache needs its slot, at Flush or at Unmount.  So what a call changes isn't on the drive when
the call returns.

The cache hands out a sector as an [`SFatCache`], which is good only until its slot is given to another sector.
The volume's code checks one it has kept across another read with ValidateFatCache, and a directory walk locks the
sector it is in.

A cluster's contents don't go through this cache: a file's go through the file's own cluster cache, and the volume
erases new clusters on the drive itself.

The volume keeps a count of its free clusters and the cluster to start looking for a free one from.  Neither is
exact.  Mounting a FAT32 volume takes them from its information sector, if that is right, and otherwise takes
every cluster but one as free and no place to start; taking and freeing clusters move the count on from there.
CountFreeClusters counts the FAT and makes the count right.

What isn't done, and the faults:

- Only the first FAT is written.  [`FatFormat`] makes two, and the second goes stale with the first change.
- This is a bug: a file that is read-only, hidden or a system file isn't found by its path, so it can't be opened,
  deleted or renamed, and RemoveDirectory takes a directory that holds only such files as empty (GetFileEntry).
- A volume without room loses clusters, or has a file's last cluster freed under it (AllocateClusters).
- A walk of more than 65,535 clusters along a chain goes wrong (SeekByClusterCount's count is 16 bits).
- An empty file in the middle of a path is taken as the root directory (GetFileEntry).
- A directory moved to another parent keeps its old `..`, and Rename has other faults.
- CreateDirectory reads memory before a path that has no backslash.
- The volume doesn't know which files are open: Delete and Rename change an open file's entry under it.
- Unmount writes over sector 0 of the drive on a FAT32 volume that has no information sector, and writes to a
  drive that isn't a volume after one kind of failed Mount.
- The label keeps ten of its eleven characters (mszLabel).
- Where `#!text char` is signed, a name with a byte of 0x80 or more is refused (CheckEntryName).
- Not there at all: FAT12, exFAT, sectors of more than 512 bytes, Unicode names, the FAT's marks for a clean
  shutdown and a hard error ([`FAT32_CLEAN_SHUTDOWN`] and [`FAT32_HARD_ERROR`] are defined and unused), marking
  bad clusters, and any locking between threads.

Most functions return an [`EFatCode`], [`FAT_SUCCESS`] or what went wrong.  [`FatCodeToString`] names one for
printing.  This is a bug: it names every code but [`FAT_SUCCESS`] as the code after it, so
[`FAT_UNKNOWN_ERROR`] prints as "CANNOT_READ_MEDIA", and it has no name for the last two codes.

On the W65C816 the reading half is hand-written assembly ([`FatVolumeW65C816.asm`]): Mount, Unmount, Flush,
GetFileEntry, FindFirstFATEntry, FindNextFATEntry, FillDirectoryEntryFromRawEntry, the functions that read the
FAT and the sector cache, and the getters that aren't written in the header.  Their C++ bodies are left out there,
and the rest, the writing, is compiled.  The assembly reaches the fields at the offsets in [`FatW65C816.inc`].
HCP65's kernal keeps the write path apart from the reading, as code seldom run, which is why its two entry points
here, CreateFATEntry and FreeDirectoryEntry, are marked not to be inlined ([`FAT_WRITE_ENTRY`]).  The sections
below describe the C++.

[`CFatImage`] mounts one on a card's image, [`FatDebug.h`]'s functions print one, and HCP65's kernal mounts one for
each card.

### [`CFatVolume::muiID`]

The volume's ID from its boot sector, a number given when it was formatted.  Only GetID reads it.

### [`CFatVolume::muiFatSize`]

How many sectors one FAT takes.

### [`CFatVolume::muiRootCluster`]

The first cluster of a FAT32 volume's root directory.  It is 0 on FAT16, whose root directory isn't in a cluster,
and the volume's code takes a directory cluster of 0 to mean that root (IsRootDirectoryCluster).

### [`CFatVolume::muiRootSector`]

The drive's sector the root directory starts at (CalculateRootSector).

### [`CFatVolume::muiFirstDataSector`]

The drive's sector cluster 2 starts at: the first after the FATs and a FAT16 volume's root directory.

### [`CFatVolume::muiHiddenSectors`]

How many of the drive's sectors come before the volume: the first sector of its partition, or 0 on a drive with no
partitions.

### [`CFatVolume::muiNoOfSectors`]

How many sectors the volume has, from its boot sector.

### [`CFatVolume::muiNoOfDataSectors`]

How many of the volume's sectors are for clusters: all but the reserved sectors, the FATs and a FAT16 volume's root
directory.

### [`CFatVolume::muiNoOfClusters`]

How many clusters the volume has.  They are numbered from 2, so the last is this number and one more.

### [`CFatVolume::muiNoOfReservedSectors`]

The drive's sector the first FAT starts at: the boot sector's count of reserved sectors with the hidden sectors
added.  It is not a count, whatever its name says.

### [`CFatVolume::muiNextFreeCluster`]

The cluster the search for a free cluster starts at, or 0xFFFFFFFF when none is known and the search starts at
cluster 2.  Each cluster taken sets it to the cluster after.  Freeing clusters doesn't lower it, so the clusters a
deleted file had are found only once the search has wrapped round.

### [`CFatVolume::muiTotalFreeClusters`]

The volume's count of its free clusters, which isn't exact until CountFreeClusters has counted them.  A cluster
taken lowers it by one and a cluster freed raises it by one.

### [`CFatVolume::muiFileSystemInfoSector`]

The drive's sector of a FAT32 volume's information sector.  Mount sets it to 0xFFFFFFFF, then to the number in the
boot sector, which counts from the volume's start, and InitialiseFat32FileSystemInfo adds the hidden sectors.  On a
FAT16 volume the number is read from bytes that are other fields there, and nothing uses it.

### [`CFatVolume::muiBytesPerCluster`]

How many bytes a cluster holds: the sector size times the sectors in a cluster.

### [`CFatVolume::muiRootDirectorySectors`]

How many sectors a FAT16 volume's root directory takes.  It is 0 on FAT32.

### [`CFatVolume::muiBytesPerSector`]

How many bytes a sector holds, at most 512.

### [`CFatVolume::muiNoOfSectorsPerCluster`]

How many sectors a cluster has, a power of two.

### [`CFatVolume::muiBytesPerSectorShift`]

The power of two the sector size is.  The three shifts are there because the sizes are powers of two, which Mount
checks: bytes and sectors are shifted and masked into sectors and clusters, not divided, and the HCP65's
processors divide in software.

### [`CFatVolume::muiBytesPerClusterShift`]

The power of two the cluster size is.

### [`CFatVolume::muiSectorsPerClusterShift`]

The power of two the sectors in a cluster are.

### [`CFatVolume::mbUseLongFilenames`]

Nothing sets it: it is whatever the volume's memory held.  Only IsUseLongFilenames reads it, and nothing calls
that.  Long names are always read and written.

### [`CFatVolume::meFileSystem`]

Which file system the volume is: [`FAT_FS_TYPE_FAT16`] or [`FAT_FS_TYPE_FAT32`] once mounted.  Mount sets it to
[`FAT_FS_TYPE_UNSPECIFIED`] first, and InitialiseVolumeParametersFromBPB sets it for each sector that is tried as a
boot sector, before it knows whether the sector is one.  So after a Mount that found no volume it can be any of
the three.

### [`CFatVolume::muiNoOfFatTables`]

How many copies of the FAT the volume has.  It is used to find where the root directory and the clusters start;
only the first copy is read or written.

### [`CFatVolume::mszLabel`]

The volume's label, with the spaces round it taken off.  Mount takes it from the boot sector, then from the root
directory if the first entry there is a label's (InitialiseVolumeLabel).

This is a bug: both take the first ten characters of the label's eleven, so a label of eleven characters loses
its last.

### [`CFatVolume::mpcDevice`]

The drive the volume is on, as Mount was given it.  The volume doesn't own it.

### [`CFatVolume::mcSectorCache`]

The cache of the FAT's and the directories' sectors.  Mount initialises it and Unmount kills it.

### [`CFatVolume::msBPB`]

A copy of the BIOS parameter block the volume was mounted from.  Only FindBiosParameterBlock uses it.

### [`CFatVolume::Mount`]

Mounts the volume that is on pcDevice.  It initialises the sector cache and the label, reads the drive's sector 0,
and finds the volume's boot sector from it (FindBiosParameterBlock), which sets the layout fields.  Then it reads
the label from the root directory (InitialiseVolumeLabel) and sets what it knows of the free clusters: no cluster
to start from and all but one free, or on a FAT32 volume what its information sector says
(InitialiseFat32FileSystemInfo).

It doesn't check whether the volume is mounted already: mounting twice without an Unmount loses the first sector
cache.  Unmount after a Mount that failed too.

- `pcDevice`: the drive.  It must stay until the volume is unmounted.
- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_READ_MEDIA`] if a sector couldn't be read;
  [`FAT_SECTOR_SIZE_NOT_SUPPORTED`] for sectors of more than 512 bytes; [`FAT_INVALID_FAT_VOLUME`] if neither
  sector 0 nor any of its four partitions is a FAT16 or FAT32 volume; [`FAT_INVALID_FAT_CACHE`] or
  [`FAT_NO_CACHE_LOCK`] from the sector cache.

### [`CFatVolume::Unmount`]

Writes what is changed to the drive and frees the volume's memory.  On a FAT32 volume it first writes the next free
cluster, the count of free clusters and the three signatures into the information sector ([`SFatFileSystemInfo`]).
Then it calls Flush, kills the label and kills the sector cache.  A sector that can't be read or written doesn't stop
it: the rest is still done and the memory is always freed.  After a Mount that failed it is meant to write nothing and
only free, and mostly does: the file system is unspecified, or no information sector is set.

This is a bug: a Mount can fail with both set.  A sector that is a FAT32 boot sector by its numbers but whose FAT
doesn't start with its media type is refused after the layout fields are set, and Unmount then writes the
signatures and two numbers that were never set into the sector that boot sector named, on a drive that isn't a
volume.

This is a bug: a FAT32 volume whose boot sector gives 0 for its information sector has none, but the numbers and
signatures are written all the same, into the drive's sector 0.  That is the volume's boot sector, or on a
partitioned drive the sector with the partition table.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_WRITE_MEDIA`] if a changed sector couldn't be written; otherwise
  [`FAT_CANNOT_READ_MEDIA`] if the information sector couldn't be read; otherwise [`FAT_NO_CACHE_LOCK`] if a sector
  was still locked, by a query that wasn't killed.

### [`CFatVolume::Flush`]

Writes every changed sector of the sector cache to the drive ([`CFatInfoSectorCache::Flush`]).  It doesn't flush
open files: each file's own changed sectors and its directory entry need [`CFatFile::Flush`] first.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_WRITE_MEDIA`] if a sector couldn't be written.

### [`CFatVolume::Erase`]

Erases the drive's sectors from uiStartSector to uiStopSectorInclusive, both included ([`CFileDrive::Erase`]).
It goes straight to the drive, not through the sector cache.  Only EraseClusterChainContents calls it.

- Returns: what the drive returned.

### [`CFatVolume::CreateDirectory`]

Makes the directory szDirectory.  Its parent must be there: only the last part of the path is made.

The public overload checks the path, looks it up (GetFileEntry) and calls the other if nothing has the name.  The
overload with psEntry cuts the path at its last backslash, looks the parent up, and writes the new entry in it
with the directory attribute (CreateFATEntry), which also takes a cluster for the directory and writes its `.` and
`..` entries.  It fills psEntry in with the new entry.

This is a bug: the overload with psEntry looks for the last backslash from the path's end backwards without
stopping at its start, so a path with no backslash in it has memory before it read.

- `szDirectory`: the directory's path, as `\Games\Mod`.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FILENAME`] for an empty path, one longer than [`FAT_MAX_PATH`], one that
  ends in a backslash or a name FAT doesn't take; [`FAT_FILENAME_ALREADY_EXISTS`] if a directory or a file has the
  name; [`FAT_DIRECTORY_DOES_NOT_EXIST`] if the parent isn't there; otherwise what looking up or writing the entry
  returned.

### [`CFatVolume::Rename`]

Gives the file or directory szOriginalFilename the path szNewFilename, which may be in another directory.  It
writes a new entry with the new name in the new path's directory (CreateFATEntry), copies the original's
attributes, dates, first cluster and size into it (CopyRawEntry), then marks the original's long name entries and
its short name's entry deleted.  The contents don't move: the new entry has the same first cluster.

It has these faults:

- A directory moved to another parent keeps its old `..` entry, which still names the old parent.
- This is a bug: it doesn't check that the new path's directory was found.  If it wasn't, the new entry is
  written from a parent entry that was never filled in.
- This is a bug: a new name with no backslash in it loses its first character.
- It doesn't know which files are open: an open file keeps writing its size and dates into the original entry's
  place.

- `szOriginalFilename`: the path of the file or directory as it is.
- `szNewFilename`: the path it is to have.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FILENAME`] if either path is empty or longer than [`FAT_MAX_PATH`];
  [`FAT_FILENAME_ALREADY_EXISTS`] if something has the new path;
  [`FAT_FILE_NOT_FOUND`] if nothing has the original; otherwise what writing the entries returned.

### [`CFatVolume::Delete`]

Deletes the file szFilename: frees its chain of clusters (FreeChain), marks its long name entries deleted
(DeleteLongNameEntries) and then its short name's entry.  The clusters' contents are left as they are.

It doesn't know which files are open: a file open on the entry keeps its clusters, which are now free, and one
opened to write copies its entry back over the deleted one when it is flushed or closed.  A file whose
path is longer than [`FAT_MAX_PATH`], as one in a directory renamed to a longer name can be, can't be deleted by it.

- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FILENAME`] for a path that is empty or longer than [`FAT_MAX_PATH`];
  [`FAT_FILE_NOT_FOUND`]; [`FAT_NOT_A_FILE`] for a directory; otherwise what reading or
  writing the FAT and the directory returned.

### [`CFatVolume::RemoveDirectory`]

Removes the directory szDirectory if it is empty.  It lists the directory, and if it finds nothing but `.` and
`..` it clears the directory attribute in the directory's entry and calls Delete, which frees its clusters and
entries as a file's.

This is a bug: the listing passes over read-only, hidden and system entries, so a directory that holds only such
files is removed, and their clusters stay taken with no entry that names them.

- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FILENAME`] for a path that is empty or longer than [`FAT_MAX_PATH`];
  [`FAT_DIRECTORY_DOES_NOT_EXIST`]; [`FAT_NOT_A_DIRECTORY`] for a file and for the root;
  [`FAT_DIRECTORY_NOT_EMPTY`]; otherwise what the listing or Delete returned.

### [`CFatVolume::AllocateClusters`]

Takes free clusters from the FAT and links them into a chain.

The overload with four arguments is the one a file grows by ([`CFatFile::AllocateClusters`]).  It takes
uiClustersNeeded clusters, the first linked after uiPreviousCluster, then erases every new cluster's sectors on the
drive (EraseClusterChainContents).  On a drive whose page is more sectors than a cluster it rounds the count up to
whole pages first; BaseLib's drives all have a page of one sector.  It doesn't use uiCursorClusterInVolume.

The overload with six arguments does the search, and the other Allocate functions call it.  It starts at the next
free cluster if one is known and at cluster 2 otherwise, and reads the FAT an entry at a time.  Each free entry it
finds it marks the end of a chain, linking the cluster taken before to it (WriteAllocatedFatEntry), until it has
uiClusterCount of them.  It then initialises the last cluster taken, and only that one: as a directory's first
cluster if psParentDirectory is given (InitializeDirectoryCluster), or by erasing it if bEraseCluster is set.  Past
the volume's last cluster it goes round to cluster 2, once (WrapAllocate).

On a volume without enough free clusters it goes wrong in these ways:

- This is a bug: if the search started at cluster 2, it returns [`FAT_UNKNOWN_ERROR`] and every cluster it took
  stays taken, linked after uiPreviousCluster.
- This is a bug: if it started further on, it returns [`FAT_INSUFFICIENT_DISK_SPACE`] and frees only the last
  cluster it took.  The others stay linked, in a chain that now ends in a free cluster.
- This is a bug: if it took no cluster at all, it frees uiPreviousCluster, the file's own last cluster, which the
  file's chain still leads to.
- After going round it searches to the volume's end again, not only back to where it started.

- `uiClustersNeeded`: how many clusters to take.  The six-argument overload refuses 0, and more than one for a
  directory, with [`FAT_UNKNOWN_ERROR`].
- `puiNewClusterInVolume`: set to the first cluster taken.
- `uiPreviousCluster`: the cluster to link the first one after, a file's last, or the end of chain mark to start a
  new chain.
- Returns: [`FAT_SUCCESS`], or one of the codes above, or what reading the FAT or erasing returned.  The
  six-argument overload returns the first cluster taken, 0 if it failed, and puts the code in *peResult.

### [`CFatVolume::FreeDirectoryEntry`]

Empties the file psEntry is the entry of.  If the entry has a first cluster, it clears the first cluster and the
size in the raw entry, fills psEntry in again from it (which makes its name the short name), copies the raw entry
over the entry in the sector cache, and frees the chain (FreeChain).  An entry with no cluster is left alone.
[`CFatFile`] calls it to open a file for overwriting and to truncate one at position 0.

- Returns: [`FAT_SUCCESS`], [`FAT_CANNOT_READ_MEDIA`], or what FreeChain returned.

### [`CFatVolume::ReadSector`]

Returns the drive's sector uiFatInfoSector from the sector cache, which reads it from the drive if it doesn't hold
it ([`CFatInfoSectorCache::ReadSector`]), and locks it there if bLock is set.

- `bLock`: whether to lock the sector in the cache.  Whoever asks must unlock it; a query records it to do so
  ([`SFatQueryState::Lock`]).
- Returns: the sector's bytes and stamp, or an empty [`SFatCache`] if it couldn't be read.

### [`CFatVolume::DirtySector`]

Marks sCachedSector's sector changed in the sector cache, so that Flush writes it.

### [`CFatVolume::CalculateFATIndexAndOffset`]

Works out where cluster uiClusterIndex's entry is in the first FAT.

- `puiOffsetInSector`: set to the entry's offset in its sector, in bytes.
- `puiSector`: set to the drive's sector the entry is in.

### [`CFatVolume::GetFileEntry`]

Finds the directory entry szPath names and fills psEntry in with it: the short name as `NAME.EXT`, the
attributes, the size, the entry's sector and offset, and its raw bytes.  An empty path or a lone backslash gets
the entry made up for the root directory (CreateFakeRootEntry).

It takes the path a part at a time (the text between backslashes), walks the directory found so far
(QueryFirstEntry, QueryNextEntry) and compares the part with each entry's long name, whatever the case, and its
short name.  It uses one query for the whole path, so it holds a locked sector a part until it ends, when it kills
the query.

A path that names nothing is not an error: it returns [`FAT_SUCCESS`] with psEntry's name empty and the rest of
psEntry untouched.  Check the name.

It has two faults:

- This is a bug: its walk passes over read-only, hidden and system entries ([`SFatQueryState::uiAttributes`]), so
  such a file or directory isn't found.  It can't be opened, deleted or renamed, and a new one can be made with
  its name.
- This is a bug: an empty file in the middle of a path, which has no first cluster, is taken as the root
  directory.  `\EMPTY.TXT\X.TXT` so finds the root's `X.TXT`, and a file or directory made at such a path is made
  in the root.

- `szPath`: the path; its first backslash can be left out.  Nothing here checks the length of the whole path.
- `psEntry`: filled in with the entry.
- Returns: [`FAT_SUCCESS`], found or not; [`FAT_INVALID_FILENAME`] for a part longer than [`FAT_MAX_PATH`] or one
  FAT doesn't take; [`FAT_NOT_A_DIRECTORY`] if a part before the last is a file with contents; otherwise what
  reading the directory returned.

### [`CFatVolume::CalculateFirstSectorOfCluster`]

Returns the drive's sector that cluster uiCluster starts at.  The cluster must be 2 or more: the clusters are
numbered from 2.

### [`CFatVolume::GetNextClusterEntry`]

Reads cluster uiCurrentCluster's entry in the FAT.

- `puiNextCluster`: set to the entry: the next cluster of the chain, an end of chain mark (FatIsEOFEntry), or 0
  for a free cluster.
- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::SeekByClusterCount`]

Follows a chain uiClusterCount clusters on from cluster uiClusterIndex.  On a FAT32 volume it calls
SeekFat32ByClusterCount; on FAT16 it reads an entry a step (IncreaseFat16ClusterAddress).

The count is 16 bits.  A caller that has more clusters to go has its count cut, which is what goes wrong in
[`CFatFile::Seek`] past 65,535 clusters.

- `puiNewClusterIndex`: set to the cluster reached.  With a count of 0 it is uiClusterIndex.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_CLUSTER`] if the chain leads to a cluster below 2;
  [`FAT_UNKNOWN_ERROR`] if the chain ends before the count does; [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::FatIsEOFEntry`]

Whether the FAT entry uiFat is an end of chain mark: 0xFFF8 or more on FAT16, 0x0FFFFFF8 or more on FAT32.  It is
false on a volume that isn't mounted.

### [`CFatVolume::FreeChain`]

Frees the chain of clusters from uiClusterIndex to its end: sets each one's FAT entry to 0 and adds one to the
count of free clusters (FreeFat16Chain, FreeFat32Chain).  The clusters' contents are left, and the next free
cluster isn't lowered.  Like every write of the FAT it changes the first FAT only.

- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_CLUSTER`] if uiClusterIndex is below 2 or the chain leads to such a
  cluster, as it does when it runs into a free one; [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::SetClusterEntry`]

Writes uiClusterInVolume as cluster uiClusterIndex's entry in the first FAT, in the sector cache
(SetFat16ClusterEntry, SetFat32ClusterEntry).  It links one cluster to the next, or ends a chain when given the
end of chain mark.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_READ_MEDIA`]; [`FAT_UNKNOWN_ERROR`] on a volume that isn't mounted.

### [`CFatVolume::ReadFatEntry`]

Reads the FAT entry at uiOffsetInSector of the drive's sector uiSector into *puiFatEntry: 16 bits on FAT16
(ReadFat16Entry), the low 28 of 32 on FAT32 (ReadFat32Entry).  The place comes from CalculateFATIndexAndOffset.  It
doesn't use uiClusterIndex.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_READ_MEDIA`]; [`FAT_UNKNOWN_ERROR`] on a volume that isn't mounted.

### [`CFatVolume::UpdateDirectoryEntry`]

Writes a file's first cluster into its directory entry, when the file had none.  If uiFirstCluster is 0 it sets
uiNewClusterInVolume as the first cluster in psEntry's raw entry, sets the raw entry's attributes to archive
alone, and copies it over the entry in the sector cache.  If uiFirstCluster isn't 0 it does nothing: the FAT
already links the new clusters to the file's last.  It doesn't use uiClustersInFile.
[`CFatFile::AllocateClusters`] calls it.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::FindFirstFATEntry`]

Starts listing the directory szParentPath and fills psQuery's current entry in with its first entry.  It looks the
directory up (GetFileEntry), starts psQuery's walk there (QueryFirstEntry), and fills the entry in from where the
walk stops: its short name, attributes, size, sector and offset and raw bytes, and then its long name over the
short one if it has one.  The entry after the last has an empty name.

Initialise psQuery before, and kill it after, also when this fails: the walk may hold a locked sector.  A
directory other than the root lists its `.` and `..` entries too.

- `szParentPath`: the directory's path; NULL, an empty path or a lone backslash for the root.
- `uiAttributes`: which entries to list ([`SFatQueryState::uiAttributes`]).  With 0, read-only, hidden and system
  entries and the label are left out.
- `ppsDirectoryEntry`: set to point at psQuery's current entry, unless NULL.
- Returns: [`FAT_SUCCESS`]; [`FAT_DIRECTORY_DOES_NOT_EXIST`]; [`FAT_NOT_A_DIRECTORY`]; otherwise what reading the
  directory returned.

### [`CFatVolume::FindNextFATEntry`]

Moves psQuery's walk to the directory's next entry (QueryNextEntry) and fills its current entry in again, as
FindFirstFATEntry does.  Past the last entry the name is empty; calling it again there leaves it so.

- `ppsDirectoryEntry`: set to point at psQuery's current entry, unless NULL.
- Returns: [`FAT_SUCCESS`], or what reading the directory returned.

### [`CFatVolume::CreateFATEntry`]

Writes a new entry named szName in the directory psParentDirectory, and fills psNewEntry in with it.

It checks the name (CheckEntryName) and makes its short name.  A name that is eight characters and three in
capitals is its own short name and takes one entry.  Any other gets a short name with a `~` and a number, made
different from the directory's others (GenerateUniqueShortNameWithSuffix), and a long name entry for every 13
characters before the short name's entry.  A directory given no cluster gets one, with its `.` and `..` entries
(AllocateDirectoryCluster).  Then it fills psNewEntry in (InitialiseNewEntry) and writes the entries
(WriteFATEntry).

It doesn't check that the directory has no entry of that name already, or that psParentDirectory is a directory:
its callers do.

- `psParentDirectory`: the raw entry of the directory to write in.  NULL, or one with no first cluster, is the
  root.
- `szName`: the name, one part of a path.
- `uiAttributes`: the entry's attributes.
- `uiEntryCluster`: the entry's first cluster: 0 for a new file or a new directory, and the cluster of what is
  being renamed.
- `psNewEntry`: filled in with the new entry, its sector and offset among it.
- Returns: [`FAT_SUCCESS`]; [`FAT_FILENAME_TOO_LONG`] for more than 255 characters; [`FAT_INVALID_FILENAME`];
  [`FAT_DIRECTORY_LIMIT_EXCEEDED`] or [`FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED`] if the directory is full; otherwise what
  taking a cluster or writing returned.

### [`CFatVolume::GetEndOfClusterMarker`]

Returns the value the volume writes in the FAT for a chain's last cluster: [`FAT16_EOC`] or [`FAT32_EOC`], and 0
on a volume that isn't mounted.

### [`CFatVolume::GetBadClusterMarker`]

Returns the FAT's value for a bad cluster: [`FAT16_BAD_CLUSTER`] or [`FAT32_BAD_CLUSTER`], and 0 on a volume that
isn't mounted.  The volume never writes it or looks for it; [`FatDebug.h`]'s printing of the FAT names such an
entry with it.

### [`CFatVolume::GetClusterEntryMask`]

Returns the bits of a FAT entry that are a cluster number: [`FAT16_CLUSTER_MASK`] or [`FAT32_CLUSTER_MASK`], and 0
on a volume that isn't mounted.

### [`CFatVolume::GetEntryCluster`]

Returns the first cluster in the raw entry psEntry: its two words put together and masked with
GetClusterEntryMask, so on FAT16 the low word alone.

### [`CFatVolume::ValidateFatCache`]

Checks that the sector cache's slot sCache came from still holds that read
([`CFatInfoSectorCache::ValidateTimeStamp`]).  The volume's code calls it before it trusts a pointer into a sector
it read before another read.

- Returns: [`FAT_SUCCESS`], or [`FAT_INVALID_FAT_CACHE`] if the slot was given to another sector.

### [`CFatVolume::FillDirectoryEntryFromRawEntry`]

Fills psEntry in from the raw entry psRawEntry: the name from its short name, as `NAME.EXT`, the attributes, the
size, and a copy of the raw entry.  It doesn't set the entry's sector and offset.

### [`CFatVolume::GetClusterSize`]

Returns how many bytes a cluster holds.

### [`CFatVolume::GetID`]

Returns the volume's ID from its boot sector.  Nothing calls it.

### [`CFatVolume::GetFatSize`]

Returns how many sectors one FAT takes.

### [`CFatVolume::GetFirstDataSector`]

Returns the drive's sector cluster 2 starts at.  Nothing calls it.

### [`CFatVolume::GetNoOfSectors`]

Returns how many sectors the volume has.  Nothing calls it.

### [`CFatVolume::GetNoOfDataSectors`]

Returns how many of the volume's sectors are for clusters.  Nothing calls it.

### [`CFatVolume::GetNumClusters`]

Returns how many clusters the volume has.  The last cluster's number is one more than this.

### [`CFatVolume::GetNoOfReservedSectors`]

Returns the drive's sector the first FAT starts at (muiNoOfReservedSectors), which isn't a count.

### [`CFatVolume::GetNextFreeCluster`]

Returns the cluster the search for a free cluster starts at, or 0xFFFFFFFF if none is known.

### [`CFatVolume::GetTotalFreeClusters`]

Returns the volume's count of its free clusters as it stands, which may be wrong: the count Mount took, moved on
by what was taken and freed since.  CountFreeClusters returns the true count.

### [`CFatVolume::CountFreeClusters`]

Counts the free clusters by reading the first FAT, a sector at a time, and counting the entries that are 0.  It
keeps the count as the volume's, so GetTotalFreeClusters is right from then on.

- `puiFreeClusters`: set to the count.
- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_READ_MEDIA`]; [`FAT_UNKNOWN_ERROR`] on a volume that isn't mounted.

### [`CFatVolume::GetFileSystemInfoSector`]

Returns the drive's sector of a FAT32 volume's information sector (muiFileSystemInfoSector).  Only a test calls it.

### [`CFatVolume::GetRootDirectorySectors`]

Returns how many sectors a FAT16 volume's root directory takes, 0 on FAT32.

### [`CFatVolume::GetSectorSize`]

Returns how many bytes a sector holds.

### [`CFatVolume::NumSectorsPerCluster`]

Returns how many sectors a cluster has.

### [`CFatVolume::BytesToSectors`]

Returns how many whole sectors uiBytes bytes are, by shifting: the number of the sector a byte offset is in.

### [`CFatVolume::OffsetInSector`]

Returns what is left of uiBytes after whole sectors, by masking: a byte offset's place in its sector.

### [`CFatVolume::BytesToClusters`]

Returns how many whole clusters uiBytes bytes are, by shifting: which cluster of a file a byte offset is in,
counting from 0.

### [`CFatVolume::OffsetInCluster`]

Returns what is left of uiBytes after whole clusters, by masking: a byte offset's place in its cluster.

### [`CFatVolume::SectorsToClusters`]

Returns how many whole clusters uiSectors sectors are, by shifting.

### [`CFatVolume::IsUseLongFilenames`]

Returns mbUseLongFilenames, which nothing sets.  Nothing calls it.

### [`CFatVolume::GetFileSystemType`]

Returns which file system the volume is: [`FAT_FS_TYPE_FAT16`], [`FAT_FS_TYPE_FAT32`], or
[`FAT_FS_TYPE_UNSPECIFIED`] if it isn't mounted.

### [`CFatVolume::GetNoOfFatTables`]

Returns how many copies of the FAT the volume has.

### [`CFatVolume::GetLabel`]

Returns the volume's label as text, with the spaces round it taken off: at most its first ten characters
(mszLabel).  The text is the volume's and goes with it at Unmount.

### [`CFatVolume::GetFileDrive`]

Returns the drive the volume is mounted on.

### [`CFatVolume::GetRootCluster`]

Returns the first cluster of a FAT32 volume's root directory, 0 on FAT16.

### [`CFatVolume::GetRootSector`]

Returns the drive's sector the root directory starts at.

### [`CFatVolume::GetPageSize`]

Returns the drive's page size in sectors ([`CFileDrive::GetPageSize`]).  BaseLib's drives all return 1.

### [`CFatVolume::GetSectorCache`]

Returns the volume's sector cache.  A caller listing a directory needs it to kill its query
([`SFatFileSystemQuery::Kill`]).

### [`CFatVolume::InitialiseFat32FileSystemInfo`]

Reads a FAT32 volume's information sector ([`SFatFileSystemInfo`]) when the volume is mounted.  It adds the hidden
sectors to muiFileSystemInfoSector, which makes it the drive's sector, and reads that sector.  If its three
signatures are right it takes the sector's next free cluster, and its count of free clusters if that is less than
the volume's clusters.  Otherwise it leaves no cluster to start from and all but one cluster free.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::PowerOfTwoShift`]

Returns the power of two uiSize is: how far 1 must be shifted left to reach it.  For a size that isn't a power of
two it returns the next one up's.

### [`CFatVolume::InitialiseVolumeParametersFromBPB`]

Works the volume's layout out from the BIOS parameter block psBPB and sets the layout fields: the sizes, the
counts of sectors and clusters, the file system, where the first FAT, the root directory and the clusters start,
the shifts, the ID and the label.  The file system follows from the cluster count.

It refuses the block if the volume would be FAT12, or if a FAT is too small for the clusters
(CheckFileAllocationTableLargeEnough).  Some fields are already set by then.

- `puiPartitionsTried`: one is added to it when the block is refused.
- `uiHiddenSectors`: the drive's sector the volume starts at, which is added to every sector number.
- Returns: false if the block is refused.

### [`CFatVolume::QueryFirstEntry`]

Starts a walk along a directory's entries and moves it to the first entry that the filter lets through.  It reads
the directory's first sector through the sector cache and locks it, records the lock in the query, points the
query at the sector's first entry, and calls QueryNextEntry for that entry.  It doesn't use bBufferLocked.

- `directory`: the directory's raw entry.  NULL, or an entry with no first cluster, is the root directory; that
  is how an empty file comes to be read as the root (GetFileEntry).
- `attributes`: the filter ([`SFatQueryState::uiAttributes`]).
- `query`: the walk's state, initialised by the caller.
- Returns: [`FAT_SUCCESS`], with the query at an entry or at the directory's end; [`FAT_NOT_A_DIRECTORY`] if the
  entry has a cluster and isn't a directory's; [`FAT_CANNOT_READ_MEDIA`]; [`FAT_NO_CACHE_LOCK`] if the query
  already holds 32 locked sectors.

### [`CFatVolume::QueryNextEntry`]

Moves a walk on to the next entry that its filter lets through, or to the directory's end.  For each entry it
comes to (FindNextRawDirectoryEntry):

- A long name entry adds its characters to the long name being gathered (ProcessQueryLongFileNameEntry).  The walk
  stops at it only if the filter is exactly [`FAT_ATTR_LONG_NAME`].
- A deleted entry drops the long name gathered and is passed over.
- Any other entry is passed over if the filter doesn't let its attributes through
  ([`SFatQueryState::uiAttributes`]).
- An entry whose first byte is 0 is the directory's end, and the walk stops there.

Where it stops, it keeps the gathered long name only if every part came just before the entry and their checksum
is the short name's.  An entry with no long name but with a lower case bit gets one made from its short name
(ConstructQueryLongFileNameFromShortName).  It doesn't use bBufferLocked.

- `bFirstEntry`: true to look at the entry the walk is at before moving on, as QueryFirstEntry asks.
- Returns: [`FAT_SUCCESS`], also at the directory's end, which the caller sees as an entry whose first byte is 0;
  otherwise what moving on returned.

### [`CFatVolume::AllocateDirectoryCluster`]

Takes one free cluster as a new directory's first: a chain of its own, its first sector holding the `.` and `..`
entries and the rest erased (the six-argument AllocateClusters).  With a NULL parent the cluster is only erased,
and gets no entries.

- `parent`: the raw entry of the directory the new one is in, which `..` names.
- `peResult`: set to the result.
- Returns: the cluster, or 0 if it failed.

### [`CFatVolume::AllocateDataCluster`]

Takes uiClusterCount free clusters as data clusters, linked after uiPreviousCluster (the six-argument
AllocateClusters, with a page of one sector).

- `bEraseCluster`: whether to erase the last cluster taken.  The others aren't erased here.
- `peResult`: set to the result.
- Returns: the first cluster taken, or 0 if it failed.

### [`CFatVolume::AllocateDataClusterEx`]

Takes clusters as AllocateDataCluster does, for a drive with a page of uiPageSize sectors: the search then steps
from page boundary to page boundary.

- Returns: the first cluster taken, or 0 if it failed.

### [`CFatVolume::FreeFat16Chain`]

Frees one cluster of a chain on FAT16, whatever its name says: reads the FAT entry at uiOffsetInSector of sector
uiSector, and writes 0 there.  FreeChain calls it for each cluster.

- `puiFreedClusterIndex`: set to what the entry held, the chain's next cluster.
- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::FreeFat32Chain`]

Frees one cluster of a chain on FAT32, as FreeFat16Chain does on FAT16.  It clears the entry's 28 bits of cluster
number and keeps its top four bits.

- `puiFreedClusterIndex`: set to what the entry held, the chain's next cluster.
- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::CalculateFATEntryIndex`]

Returns how many bytes from the FAT's start cluster uiClusterIndexInFAT's entry is: twice the cluster on FAT16,
four times on FAT32.

- Returns: the offset, or 0xFFFFFFFF on a volume that isn't mounted.

### [`CFatVolume::FatLongEntryChecksum`]

Returns the checksum of a short name, which each of a name's long name entries carries: over the name's 11 bytes,
the sum so far turned right one bit and the byte added.

- `szFilename`: the 11 bytes of a raw entry's short name.

### [`CFatVolume::CalculateRootSector`]

Returns the drive's sector the root directory starts at: on FAT32 the first sector of the root's cluster, on
FAT16 the sector after the last FAT.

### [`CFatVolume::SetFat16ClusterEntry`]

Writes the low 16 bits of uiClusterInVolume as the FAT entry at uiOffsetInSector of sector uiFirstClusterSector,
in the sector cache, and marks the sector changed.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::SetFat32ClusterEntry`]

Writes the low 28 bits of uiClusterInVolume as the 32-bit FAT entry at uiOffsetInSector of sector
uiFirstClusterSector, in the sector cache, and marks the sector changed.  The entry's top four bits become 0.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::IncreaseFat16ClusterAddress`]

Reads the 16-bit FAT entry at uiOffsetInSector of sector uiSector into *puiClusterIndex: one step along a chain,
for SeekByClusterCount.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::IncreaseFat32ClusterAddress`]

Reads the low 28 bits of the FAT entry at uiOffsetInSector of sector uiSector into *puiClusterIndex.
SeekByClusterCount's loop names it for FAT32, but a FAT32 volume never gets to that loop.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::SeekFat32ByClusterCount`]

Follows a chain uiClusterCount clusters on from uiClusterIndex on a FAT32 volume.  It reads each sector of the FAT
once for as long as the chain stays in it, which a long file's mostly does.

- `puiNewClusterIndex`: set to the cluster reached.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_CLUSTER`] if the chain leads to a cluster below 2;
  [`FAT_UNKNOWN_ERROR`] if the chain ends before the count does; [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::ReadFat16Entry`]

Reads the 16-bit FAT entry at uiOffsetInSector of sector uiSector into *puiFatEntry.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::ReadFat32Entry`]

Reads the low 28 bits of the FAT entry at uiOffsetInSector of sector uiSector into *puiFatEntry.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::WriteFat16Entry`]

Marks a cluster taken on FAT16 and links it into its chain: writes the end of chain mark as the entry at
uiOffsetInSector of sector uiSector, and writes uiCluster as the entry at uiPreviousOffset of uiPreviousSector,
which is the entry of the cluster before.

- `uiCluster`: the cluster being taken.
- `uiPreviousFatEntry`: the cluster before, or the end of chain mark if there is none; nothing is linked then.
- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::WriteFat32Entry`]

Marks a cluster taken on FAT32 and links it into its chain, as WriteFat16Entry does on FAT16.  The entry of the
cluster before keeps its top four bits.

- `uiClusterIndexInTable`: the cluster being taken.
- `uiPreviousFatEntry`: the cluster before, or the end of chain mark if there is none; nothing is linked then.
- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_READ_MEDIA`].

### [`CFatVolume::WriteAllocatedFatEntry`]

Takes the free cluster uiClusterIndexInTable: sets the next free cluster to the one after it, takes one off the
count of free clusters, and writes its FAT entry and the link to it (WriteFat16Entry or WriteFat32Entry).

- Returns: what the write returned, or [`FAT_UNKNOWN_ERROR`] on a volume that isn't mounted.

### [`CFatVolume::SetNextFreeCluster`]

Sets the cluster the search for a free cluster starts at.

### [`CFatVolume::SetTotalFreeClusters`]

Sets the volume's count of its free clusters.

### [`CFatVolume::FindNextPageCluster`]

Returns the first cluster from uiCluster on that starts on a page boundary of the drive, looking at most uiStep
clusters on.  It applies only when a cluster is fewer sectors than a page; otherwise, as on all of BaseLib's
drives, it returns uiCluster.

### [`CFatVolume::HasNextFreeCluser`]

Whether a cluster to start the search for a free one from is known, and isn't past the volume's last cluster.

### [`CFatVolume::CalculateClusterStepSize`]

Returns how many clusters the search for a free cluster steps by until it finds its first: the clusters in a page
of uiPageSize sectors when a cluster is fewer sectors than that, and otherwise 1.

### [`CFatVolume::WrapAllocate`]

Decides what the search for free clusters does when it passes the volume's last cluster.

- If the search started past cluster 2 and hasn't gone round yet, it sets the search to cluster 2, notes that it
  went round, and returns [`FAT_SUCCESS`].
- If it has gone round and is at or past where it started, it frees the chain from uiLastFatEntry on (FreeChain)
  and returns [`FAT_INSUFFICIENT_DISK_SPACE`].
- Otherwise, which is a search that started at cluster 2, it returns [`FAT_UNKNOWN_ERROR`] and frees nothing.

uiLastFatEntry is the last cluster the search took, so only that one is freed.  If it took none, it is the cluster
the new ones were to be linked after, which is then freed though its file still has it.  AllocateClusters lists
what follows from this.

- `uiStartCluster`: where the search started.
- `uiLastFatEntry`: the last cluster linked.
- `pbWrappedAround`: whether the search has gone round; set when it does.
- `puiClusterIndex`: the search's cluster; set to 2 when it goes round, with its entry's place in the two after.

### [`CFatVolume::InitialiseAllocatedFatCluster`]

Makes a cluster just taken ready: as a directory's first cluster if psParentDirectory is given
(InitializeDirectoryCluster), and otherwise erased if bZero is set (EraseClusterContents), or left as it is.

- Returns: [`FAT_SUCCESS`], or what the directory's sector or the erasing returned.

### [`CFatVolume::EraseClusterContents`]

Erases the sectors of cluster uiCluster on the drive itself ([`CFileDrive::Erase`]), not through a cache.

- Returns: [`FAT_SUCCESS`], or [`FAT_CANNOT_WRITE_MEDIA`].

### [`CFatVolume::InitializeDirectoryCluster`]

Makes cluster uiCluster a new directory's first.  It sets the cluster's first sector to zeros in the sector cache
and writes two entries there: `.` with the cluster itself, and `..` with the parent's first cluster, or 0 when the
parent is a FAT32 volume's root.  It erases the cluster's other sectors on the drive.

- `psDirectoryParent`: the raw entry of the directory the new one is in.
- Returns: [`FAT_SUCCESS`], [`FAT_CANNOT_READ_MEDIA`] or [`FAT_CANNOT_WRITE_MEDIA`].

### [`CFatVolume::InitialiseDottyDirectoryEntry`]

Fills the raw entry psEntries in as a directory's `.` or `..` entry: sz's two characters and nine spaces as the
name, the directory attribute, size 0, uiCluster as the first cluster, and the time now as its dates.

- `sz`: `. ` or `..`.

### [`CFatVolume::IsFreeFat`]

Whether the FAT entry uifat says its cluster is free: its cluster bits are 0.  It is true on a volume that isn't
mounted.

### [`CFatVolume::CreateFakeRootEntry`]

Fills psEntry in as an entry for the root directory, which has none on the volume: the name "ROOT", the directory
attribute, size 0, sector 0 and offset 0, and the root's cluster as its first, which is 0 on FAT16.  It leaves the
raw entry's dates as they were.

- Returns: [`FAT_SUCCESS`].

### [`CFatVolume::GetDirectoryCluster`]

Returns the first cluster of the directory whose raw entry is psParentDirectory.  For NULL, or an entry with no
first cluster, it returns the root's, which is 0 on FAT16.

### [`CFatVolume::GetDirectorySector`]

Returns the drive's sector the root directory starts at if psParentDirectory is NULL or has no first cluster, and
0 for any other directory, whose sectors FindEnoughEntries works out from its cluster.

### [`CFatVolume::FindEnoughEntries`]

Finds room in the directory psParentDirectory for iLFNEntriesNeeded entries in a row.  It reads the directory a
sector at a time through the sector cache and counts the free entries it passes in a row, deleted ones and ones
never used.  It stops when the run is long enough, or at the first entry never used: everything after that is
free.  Where the directory's chain ends first, it takes a new, erased cluster and links it on.

What it sets is the place of the last entry it counted, not the run's first; RewindFoundEntries steps back.

- `puiLastDirectoryCluster`: set to the cluster before, each time it moves to the directory's next cluster.
- `puiDirectoryCluster`, `puiFirstSectorOfCluster`, `puiSector`: set to the cluster, its first sector and the
  sector that the entry is in.
- `piLFNEntriesFound`: set to how many free entries in a row it counted.
- `ppsParentEntry`: set to point at the entry, in the sector cache.
- Returns: [`FAT_SUCCESS`]; [`FAT_DIRECTORY_LIMIT_EXCEEDED`] when the entries passed and those needed come to
  65,535; [`FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED`] past a FAT16 root directory's last sector; otherwise what reading
  the FAT or taking a cluster returned.

### [`CFatVolume::RewindFoundEntries`]

Steps back from the last entry of a run of free entries to its first: one entry fewer than iLFNEntriesFound,
through the sector cache, into the sector before or the directory's cluster before (FindPreviousCluster) where the
run started there.  It updates the four places it is given.

- `uiFirstDirectoryCluster`: the directory's first cluster, to find a cluster's one before from.
- Returns: [`FAT_SUCCESS`], [`FAT_CANNOT_READ_MEDIA`] or [`FAT_CORRUPTED_FILE`].

### [`CFatVolume::FindPreviousCluster`]

Finds the cluster before uiCluster in the chain that starts at uiFirstCluster, by following the chain from its
start.

- `puiPreviousCluster`: set to the cluster whose FAT entry is uiCluster.
- Returns: [`FAT_SUCCESS`]; [`FAT_CORRUPTED_FILE`] if no cluster of the chain leads to uiCluster, as when it is the
  first; or what reading the FAT returned.

### [`CFatVolume::FindBiosParameterBlock`]

Finds the volume's boot sector, starting from the drive's sector 0, and sets the layout from it.  It tries sector
0 as a boot sector itself, for a drive with no partitions.  If that isn't one, it tries the first sector of each
of sector 0's four partitions in turn ([`SFatPartitionEntry`]), skipping one that reaches past the drive's end.  It
doesn't read a partition's type.

A sector is taken as a volume's boot sector if its sector size and sectors in a cluster are powers of two, not
0, the volume it describes is FAT16 or FAT32 with FATs large enough (InitialiseVolumeParametersFromBPB), and the
first byte of its first FAT is its media type.

- `sMBRSector`: the drive's sector 0 from the sector cache.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FAT_VOLUME`] if nothing it tried is one;
  [`FAT_SECTOR_SIZE_NOT_SUPPORTED`] as soon as one has sectors of more than [`MAX_SECTOR_LENGTH`] bytes;
  [`FAT_CANNOT_READ_MEDIA`]; [`FAT_INVALID_FAT_CACHE`] if sector 0 left the cache meanwhile.

### [`CFatVolume::CheckSectorsPerClusterIsPowerOfTwo`]

Whether uiSectorsPerCluster is a power of two.  It must not be 0, which would loop for ever; its caller checks.

### [`CFatVolume::CheckFileAllocationTableLargeEnough`]

Whether a FAT of uiFatSize sectors has room for uiNoOfClusters entries, of two bytes on FAT16 and four on FAT32.

### [`CFatVolume::GenerateUniqueShortNameWithSuffix`]

Changes the short name szShortName, which was made from a long name, until no entry of the directory
psParentDirectory has it: it puts a `~` and a number at the end of the name's eight characters
([`GenerateShortNameWithSuffix`]) and walks the directory comparing, with the next number each time one matches.

What it does differs from that in three ways:

- The numbers it tries are 0, 2, 4 and so on.  After a match it writes the next number, and then at the top of
  its loop the one after over it, before it compares.
- On a name of fewer than six characters the second number goes after the first, not in its place: `ABCD~0`,
  then `ABCD~0~2`, then `ABCD~0~4`.
- Its walk passes over read-only, hidden and system entries, so it can give a name one of those has.

- `szShortName`: the 11 bytes of the raw entry's short name, changed in place.
- Returns: [`FAT_SUCCESS`], or what walking the directory returned.

### [`CFatVolume::InitialiseNewEntry`]

Fills psNewEntry in for a new entry: szName as its name, the attributes, size 0, and in the raw entry the
attributes, uiEntryCluster as the first cluster, and the time now as its create and modify time and access date.
It leaves the raw entry's short name, which CreateFATEntry has made.

### [`CFatVolume::InitialiseParentEntry`]

Fills psParentEntry in as one long name entry, whatever its name says: the checksum, the long name attributes, its
number iLFNEntriesFound with [`FAT_FIRST_LFN_ENTRY`] added on the entry of the name's last part, and the 13
characters of szName that go with the number.

- `psParentEntry`: the entry to fill in, in the parent directory's sector.
- `cChecksum`: the short name's checksum.
- `iLFNEntriesNeeded`: how many entries the name takes, its short name's among them.
- `iLFNEntriesFound`: which long name entry this is, from 1 for the name's first 13 characters.

### [`CFatVolume::SetQueryLongFilenamePart`]

Copies the characters of the long name entry the walk is at into the query's long name, at the place its number
gives: 13 characters, or 9 for the 20th entry, which is all the name has room for.

### [`CFatVolume::FindNextRawDirectoryEntry`]

Moves a walk on by one raw entry.  Inside a sector it steps to the next entry.  At a sector's last entry it works
out the next sector (FindNextRawDirectoryEntryCluster, FindNextRawDirectoryEntrySectorInCluster), reads and locks
it, unlocks the one it left, and points the query at its first entry.  A walk that is past the directory's last
sector stays there.

- Returns: [`FAT_SUCCESS`]; [`FAT_SHORT_NAME_FOUND`] when the walk is at, or has just reached, the end past the
  last sector, which QueryNextEntry turns into success; [`FAT_INVALID_FAT_CACHE`]; [`FAT_CANNOT_READ_MEDIA`];
  [`FAT_NO_CACHE_LOCK`].

### [`CFatVolume::EndQuery`]

Ends a walk that has gone past its directory's last sector: sets the query's own end entry to zeros and points the
query at it.  The directory's real last entry, in the sector cache, is left alone.

- Returns: [`FAT_SHORT_NAME_FOUND`], which here means the end.

### [`CFatVolume::LongNameCharToWideChar`]

Returns the character of szName at uiLFNIndex and uiNameIndex together, as a long name entry holds it: the byte
widened to 16 bits, the name's ending 0 as 0, and [`FAT_LONG_NAME_END_WCHAR`] for a place past that.  Where
`#!text char` is signed a byte of 0x80 or more is widened with its sign.

### [`CFatVolume::GenerateDirectoryEntryNameParts`]

Writes one character of a long name into a long name entry: LongNameCharToWideChar's 16 bits at aui, low byte
first.

### [`CFatVolume::InitialiseVolumeLabel`]

Reads the volume's label from the root directory when the volume is mounted.  It starts a walk of the root that
lets the label's entry through, and if the entry the walk stops at has the label attribute alone, takes the first
ten characters of its short name as the label, in place of the boot sector's.  A label's entry that isn't the
first the walk stops at isn't found.

- Returns: what starting the walk returned.

### [`CFatVolume::FindNextRawDirectoryEntrySectorInCluster`]

Moves a walk to the directory's next cluster, whatever its name says: reads the FAT entry of the walk's cluster,
and either ends the walk, at the chain's end (EndQuery), or sets the walk's cluster and its sector 0.

- `puiSector`: set to the next cluster's first sector.
- Returns: [`FAT_SUCCESS`]; [`FAT_SHORT_NAME_FOUND`] at the chain's end; or what reading the FAT returned.

### [`CFatVolume::FindNextRawDirectoryEntryCluster`]

Moves a walk to the next sector of its cluster, or of a FAT16 volume's root directory, whatever its name says.  Past
the root directory's last sector it ends the walk (EndQuery).

- `puiSector`: set to the next sector.
- Returns: [`FAT_SUCCESS`], or [`FAT_SHORT_NAME_FOUND`] at the root directory's end.

### [`CFatVolume::IsFreeDirectoryEntry`]

Whether the raw entry psEntry can be used for a new entry: its first byte is [`FAT_DELETED_ENTRY`], or 0.

### [`CFatVolume::IsLastDirectoryEntry`]

Whether the raw entry psEntry was never used, which also says no entry follows it in the directory: its first byte
is 0.

### [`CFatVolume::ProcessQueryLongFileNameEntry`]

Takes the long name entry a walk is at into the long name the query is gathering.  An entry marked as the name's
last part, which comes first, starts a name: the query takes its checksum and expects its number.  An entry
with the query's checksum and the number expected has its characters copied in (SetQueryLongFilenamePart), and the
number expected goes down by one.  Any other entry drops what was gathered.

### [`CFatVolume::ConstructQueryLongFileNameFromShortName`]

Makes the query's long name from the short name of the entry the walk is at, with the name's eight characters,
its three, or both in lower case as the entry's lower case bits say
([`ConstructFatLongFileNameFromShortName`]).

### [`CFatVolume::EraseClusterChainContents`]

Erases the sectors of every cluster of the chain from uiCluster to its end, on the drive itself (Erase).  The
four-argument AllocateClusters erases a file's new clusters with it.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_WRITE_MEDIA`]; or what reading the FAT returned.

### [`CFatVolume::GetRootDirectorySector`]

Returns the drive's sector after the last FAT, which is where a FAT16 volume's root directory starts.

### [`CFatVolume::HasNoMoreEntries`]

Whether psQuery's walk has no current entry at all.  It is never so after a walk that started: the end of a
directory is an entry of zeros, not a missing one, and a caller sees it as an empty name.

### [`CFatVolume::TerminalQueryEntry`]

Empties the name of psQuery's current entry.  It is called only when HasNoMoreEntries is true, which it never is.

- Returns: [`FAT_SUCCESS`].

### [`CFatVolume::CalculateQuerySector`]

Returns the drive's sector psQuery's walk is in, from its cluster and its sector in the cluster, or its sector in
a FAT16 volume's root directory.

### [`CFatVolume::CalculateQuerySectorOffset`]

Returns how many bytes psQuery's current entry is from the start of its sector.  At a directory's end past its
last sector the entry is the query's own and the number means nothing.

### [`CFatVolume::CheckEntryName`]

Checks that szName can be an entry's name ([`IsIllegalFilename`]).  A name can't end in a full stop or have a
character below a space or one of `" * + , / : ; < = > ? [ \ ] |`.

Where `#!text char` is signed, a byte of 0x80 or more counts as below a space, so a name with an accented letter
is refused.

- Returns: [`FAT_SUCCESS`]; [`FAT_FILENAME_TOO_LONG`] for more than [`FAT_MAX_FILENAME`] characters;
  [`FAT_INVALID_FILENAME`].

### [`CFatVolume::WriteFATEntry`]

Writes a new entry's raw entries into the directory psParentDirectory.  It finds room (FindEnoughEntries) and
steps back to the room's first entry (RewindFoundEntries).  Then it writes the long name entries, the name's last
part first (InitialiseParentEntry), and after them the short name's entry from psNewEntry, marking each sector
changed.  From one entry to the next it moves into the next sector (IncrementDirectorySector) or the next cluster,
which is added if the directory ends (IncrementOrAllocateDirectoryCluster).

- `psNewEntry`: its raw entry is the short name's entry to write; its sector and offset are set to where that
  went.
- `iLFNEntriesNeeded`: how many entries to write, the short name's among them; 1 for a short name alone.
- Returns: [`FAT_SUCCESS`]; the directory's limits as FindEnoughEntries returns them; [`FAT_INVALID_FAT_CACHE`];
  otherwise what reading the directory or taking a cluster returned.

### [`CFatVolume::IsRootDirectoryCluster`]

Whether uiDirectoryCluster is 0, which as a directory's cluster means a FAT16 volume's root directory.
UpdateDirectoryEntry and CreateFATEntry also ask it whether an entry has no cluster.

### [`CFatVolume::IncrementDirectorySector`]

Adds one to *puiSector, to move on a sector inside a directory's cluster or a FAT16 volume's root directory.

- Returns: [`FAT_SUCCESS`], or [`FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED`] past the root directory's last sector.

### [`CFatVolume::IncrementOrAllocateDirectoryCluster`]

Moves on to a directory's next cluster.  Where the chain ends it takes a new, erased cluster, linked after
uiLastDirectoryCluster (AllocateDataCluster, then SetClusterEntry again).

- `puiSector`: set to the first sector of the cluster moved to.
- `puiDirectoryCluster`: the cluster to move on from; set to the one moved to.
- Returns: [`FAT_SUCCESS`], or what reading the FAT or taking a cluster returned.

### [`CFatVolume::DeleteLongNameEntries`]

Marks deleted the long name entries that belong to the short name's entry at uiSectorAddress and uiSectorOffset.
It lists the directory szParentPath with long name entries let through, remembers each run of them that carries
uiChecksum, and when it reaches the entry at that place sets the first byte of each of the run to
[`FAT_DELETED_ENTRY`].  Long name entries elsewhere with the same checksum are another name's and are left.

Call it before the short name's entry is marked deleted: a listing passes over deleted entries.

- Returns: [`FAT_SUCCESS`], also when the entry wasn't reached; or what the listing or reading a sector returned.

### [`CFatVolume::CopyRawEntry`]

Copies a raw entry's fields from psOriginalEntry to psNewEntry, all but the short name: the attributes, the lower
case bits, the dates and times, the first cluster and the size.  Rename calls it.
