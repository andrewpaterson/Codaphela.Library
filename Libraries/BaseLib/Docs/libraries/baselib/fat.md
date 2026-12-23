# FAT File System

BaseLib reads and writes FAT16 and FAT32 volumes.  It is the HCP65's file system: the kernal reads and writes its SD
cards with it, and the programs on this computer that make and check a card (the build's card maker, the IDE, the
emulator) use the same code on a card's image file.

A volume sits on a drive, which is anything that reads and writes numbered sectors.  This page goes up from there:
the drives, mounting a volume, its two caches, clusters, directories and names, files, formatting, and the helpers
for card images.  The ordinary files of this computer are on the [Files](files.md) page.

## Parts

| Part | What it is |
|---|---|
| [`CFileDrive`] | A drive of fixed-size sectors, read, written and erased by number. |
| [`CFatVolume`] | A mounted volume: its layout, its FAT, its directories. |
| [`CFatInfoSectorCache`] | The volume's cache of its own sectors: the FAT, the directories, the boot sectors. |
| [`CFatFile`] | One open file on a volume. |
| [`CFatClusterCache`] | An open file's cache of the one cluster it is reading or writing. |
| [`CFatAbstractFile`] | An open [`CFatFile`] as a [`CAbstractFile`], so the file readers of the Files page can read it. |
| [`FatFormat`], [`FatFormatPartitioned`] | Make an empty volume on a drive. |
| [`CFatImage`] | A card's image file opened, changed and saved. |

Almost every function returns an [`EFatCode`]: [`FAT_SUCCESS`], or what went wrong.

## Drives

A [`CFileDrive`] has a sector size and a number of sectors, and reads, writes and erases whole sectors.  The volume
and its caches reach the storage only through it.  The drives are:

- [`CMemoryDrive`]: the sectors are one block of memory, all zeros to start with.  The tests use it, and the
  emulator for a card it is given as bytes.
- [`CImageFileDrive`]: a card's image file.  It is described below.
- [`CKernalSDCard`], the kernal's: a real SD card.
- The FAT tests have one of their own that keeps only the sectors written, so a test can have a 4 GB drive.

[`CFileDrive::GetTotalSectors`] returns the last sector's number, which is one less than how many there are.
[`FatFormat`] takes it as the drive's size, so a volume it makes leaves the drive's last sector unused.

A drive can say its page size in sectors ([`CFileDrive::GetPageSize`]), and [`CFatVolume::AllocateClusters`] rounds
what it takes up to whole pages when a page is bigger than a cluster.  No drive says anything but 1, so that code
isn't used.

### An image file as a drive

A [`CImageFileDrive`] never holds the image whole.  A 512 MB card would need 512 MB in one piece, which a 32-bit
process often hasn't.

- A sector is read from the file, unless it was written or erased since.
- A sector written is kept in memory, a block each, in a map from its number.  An erased one is kept as no block,
  and reads as zeros.
- [`CImageFileDrive::Save`] writes the changed sectors.  Into the file the drive came from, they are written over
  its own and no longer kept.  Into another file, that file is made a copy of the first and then has them written
  into it, and the drive keeps them.  The two names are compared as full paths, as a copy over the drive's own file
  would empty it.
- [`CImageFileDrive::Kill`] drops what wasn't saved.

A part sector at the end of the file isn't one of the drive's sectors.

## Mounting a volume

[`CFatVolume::Mount`] finds the volume on the drive and works out its layout.

1. It reads sector 0 and takes it as the volume's boot sector, which is right for a drive with no partition table.
2. If that isn't a volume, it takes sector 0 as a partition table and tries each of its four partitions in turn
   ([`CFatVolume::FindBiosParameterBlock`]).  A partition that reaches past the drive's end is skipped.
3. It reads the volume's label from the root directory's label entry, or from the boot sector if there is none.
4. On FAT32 it reads the count of free clusters from the file system information sector.

A boot sector is taken as a volume's only if all of these hold, and otherwise the next partition is tried:

- Its sector size and sectors per cluster aren't zero and are powers of two.  The code turns bytes into sectors and
  clusters by shifting, as the HCP65's processors divide in software.
- It has more than 4,084 clusters ([`FAT12_MAX_CLUSTERS`]).  Fewer is FAT12, which isn't supported.
- Its FAT is big enough for its clusters.
- The first byte of its FAT is its media type.

A sector size above 512 bytes ([`MAX_SECTOR_LENGTH`]) fails the mount with [`FAT_SECTOR_SIZE_NOT_SUPPORTED`].  A
volume of up to 65,524 clusters ([`FAT16_MAX_CLUSTERS`]) is FAT16, and a bigger one FAT32.

[`CFatVolume::Unmount`] writes FAT32's free cluster count back, writes every changed sector to the drive and frees the
cache.  If the drive refuses a sector it still frees everything, and returns what failed.  It is called after a mount
that failed too, as it frees what the mount made.  It then writes nothing, but for one kind of failed mount: see Not
done.

### Free clusters

The volume keeps a count of its free clusters and the cluster to start looking for a free one from.  Taking a cluster
and giving one back keep both up to date.

On FAT32 they start as the file system information sector's ([`SFatFileSystemInfo`]), if its three signatures are
right and its count is less than the volume's clusters.  Otherwise, and on FAT16, which has no such sector, the
volume starts by taking every cluster but one as free.

That count can be wrong: another computer may have left the sector stale.  [`CFatVolume::CountFreeClusters`] counts
the free entries in the first FAT instead, a sector at a time, and keeps the result as the volume's count.
[`FatGetSpaceFromImage`] does that for a card image.

## Sector cache

The volume reads and changes its own sectors through a [`CFatInfoSectorCache`]: the boot sectors, the FAT and every
directory.  File contents don't go through it.

The cache is a linked list of slots, each a [`CFatSectorCache`] with its sector's bytes straight after it.  A sector
is looked for along the list.  When it isn't there:

- an empty slot is used if there is one;
- else a slot is added, if fewer than three of the slots are unlocked;
- else the unlocked slot read longest ago is written to the drive, if it was changed, and used.

So the cache grows only when its sectors are locked, and a volume with nothing locked keeps three sectors.

**Handles and stamps.**  [`CFatInfoSectorCache::ReadSector`] returns an [`SFatCache`]: a pointer to the bytes and
the stamp of the read that put them there.  A slot given to another sector gets a new stamp, so code that kept a
handle across other reads asks whether it is still good ([`CFatVolume::ValidateFatCache`]), and fails with
[`FAT_INVALID_FAT_CACHE`] if it isn't.

**Locks.**  A locked slot isn't given to another sector.  A walk along a directory locks the sector it is in and
unlocks the one it has left.  It can hold up to 32 at once ([`FAT_MAX_SECTOR_QUERY_LOCKS`]), and ending the walk
unlocks what it still holds.  A cache killed with a sector still locked makes [`CFatVolume::Unmount`] return
[`FAT_NO_CACHE_LOCK`], if nothing else went wrong.

**Changes.**  A changed sector is marked, and is written when its slot is taken or the cache is flushed.  Nothing
flushes it on its own, so a file written and closed has its directory entry and its FAT chain only in the cache until
[`CFatVolume::Flush`] or [`CFatVolume::Unmount`].  The kernal flushes the volume after every call that changes a card
([The kernal's file system](../../hcp65/design/kernal.md#file-system)).

## Clusters

A file's or a directory's contents are a chain of clusters.  The FAT has an entry a cluster, 2 bytes on FAT16 and 4
on FAT32, holding the number of the next cluster in the chain or the end mark.  An entry of zero is a free cluster.

**Taking clusters** ([`CFatVolume::AllocateClusters`]).  The search starts from the volume's next-free cluster, or
from cluster 2 if it has none, and goes up the FAT.  Each free entry found is linked on to the chain.  At the end of
the FAT it goes round to cluster 2 once.  With clusters still wanted after that the volume is full and the call
fails.  What it does then with the clusters it took is wrong: see Not done.

**What a new cluster holds.**  The clusters taken for a file are erased on the drive, so they read as zeros.  A new
directory's cluster gets its two own entries, `.` and `..`, and its other sectors are erased.

**Giving clusters back** ([`CFatVolume::FreeChain`]).  Each entry of the chain is set to zero, and the free count
goes up by one for each.

**Following a chain** ([`CFatVolume::SeekByClusterCount`]).  A chain only goes forward.  The FAT32 walk reads each
FAT sector once while the chain stays in it.

## Directories and names

A directory is a chain of 32 byte entries ([`SFatRawDirectoryEntry`]).  A FAT16 volume's root directory is not a
chain: it is a fixed run of sectors before the clusters, 512 entries on a volume BaseLib formats.

**Short and long names.**  Every file has a short name: eight characters and three, in capitals.  A name that isn't
one already also gets long name entries, written before the short name's entry, 13 characters each and up to 20 of
them.  Each carries a checksum of the short name it belongs to.

**Making a name** ([`CFatVolume::CreateFATEntry`]).

- The name is refused if it is longer than 255 characters ([`FAT_MAX_FILENAME`]), ends in a full stop, or has a
  control character or one of `" * + , / : ; < = > ? [ \ ] |` ([`ILLEGAL_CHARS`]).  It may start with a full stop.
- A name in capitals that fits eight and three is written as its short name's entry only.
- Any other name gets a short name made from it with `~` and a number that no entry of the directory has
  ([`CFatVolume::GenerateUniqueShortNameWithSuffix`]), and its long name entries.  The numbers tried are 0, 2, 4
  and on, and entries that are read-only, hidden or system aren't compared.
- The entries go in the first run of free entries long enough.  A directory with no such run gets another cluster.
  A full FAT16 root directory returns [`FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED`], and a directory can't have more than
  65,535 entries.

A long name's characters are the name's bytes, each widened to 16 bits.  Nothing converts to or from Unicode.

**Finding a name** ([`CFatVolume::GetFileEntry`]).  A path's parts are separated by backslashes, and it is looked up
a part at a time from the root.  Each part is compared with every entry's long name and short name, whatever the
case: `SONG.MOD` finds the entry whose long name is `Song.mod`.  The answer is an [`SFatDirectoryEntry`]: the raw
entry, and the sector and offset it is at.

Two things about its answer need care:

- A name that isn't there is not an error.  It returns [`FAT_SUCCESS`] with an entry whose name is empty.
- An empty path, or a backslash alone, is the root directory, and gets an entry made up for it.

**Listing a directory.**  [`CFatVolume::FindFirstFATEntry`] and [`CFatVolume::FindNextFATEntry`] walk a directory
through an [`SFatFileSystemQuery`], giving each entry with its long name.  The last one has an empty name.  The query
is killed afterwards, which unlocks its sectors.

**Changing a directory.**

- [`CFatVolume::CreateDirectory`] makes a directory in one that exists.  It returns
  [`FAT_FILENAME_ALREADY_EXISTS`] for a name that is there.
- [`CFatVolume::Delete`] frees a file's clusters, marks its long name entries and then its short name's entry as
  deleted.  A directory is refused ([`FAT_NOT_A_FILE`]).
- [`CFatVolume::RemoveDirectory`] removes a directory that has nothing in it but `.` and `..`
  ([`FAT_DIRECTORY_NOT_EMPTY`] otherwise).  It makes the entry a file's and deletes it as one.
- [`CFatVolume::Rename`] makes an entry of the new name, copies the old entry's contents into it and deletes the
  old one.  The new name may be in another directory of the same volume.  A new name that is there already is
  refused.

**Dates.**  An entry's create, modify and access dates are set from the host's clock, in local time
([`FatEncodeDateTime`]).  FAT's dates go from 1980 to 2107: a time before 1980, as a machine with no clock has, is
written as 1 January 1980, and one after 2107 as the last second FAT can hold.  An entry's dates are decoded only
when asked for ([`FatDecodeDateTime`]), as the HCP65's processors are slow at it.  [`FatSetCreateDateTime`] and
[`FatSetModifyDateTime`] put the time now into a raw entry, date and time from one reading of the clock.

### Name functions

[`FatFilenameHelper.h`] has the functions [`CFatVolume`] works on names and paths with.  A raw short name is the 11
bytes an entry holds, padded with spaces and with no full stop: `SONG    MOD`.

| Function | Does |
|---|---|
| [`IsIllegalFilename`], [`IsIllegalFilenameCharacter`] | Say whether a name, or one character, is refused. |
| [`GetFatShortNameForEntry`] | Makes a raw short name from a name.  A name that needs long name entries gets its first characters without spaces and full stops, and [`FAT_LFN_GENERATED`] is returned.  Told that long names are off, it returns [`FAT_INVALID_FILENAME`] for such a name. |
| [`GenerateShortNameWithSuffix`] | Writes `~` and a number over the end of a raw short name's first eight characters: 12 makes `LONGNAMETXT` into `LONGN~12TXT`. |
| [`GetFatLongNameForEntry`] | Widens a name's bytes to 16 bits. |
| [`CopyLongFilenameIntoString`] | Narrows a long name back into a `char` buffer.  It copies nothing if the buffer holds an empty text already. |
| [`ConvertFATShortInternalNameInto8Dot3Format`] | Writes a raw short name as text: `SONG.MOD`. |
| [`ConstructFatLongFileNameFromShortName`] | The same in 16 bit characters, with the name, the extension or both in lower case if asked. |
| [`CompareFatShortName`], [`CompareFatLongName`] | Say whether two raw short names are the same bytes, and whether two long names are the same whatever the case.  Both are true for a match, and neither gives an order. |
| [`MatchesFatFileName`] | Compares one part of a path with an entry's long and short names. |
| [`StepPathOverSlash`], [`StepPathToSlash`] | Step past a backslash if there is one, and back to the last backslash before a place.  The second has no limit, so its path must have a backslash. |
| [`ParsePathAndFilename`] | Splits a path at its last backslash: `\dir\f.txt` into `\dir` and `f.txt`. |

## Files

A [`CFatFile`] is one open file.  It is initialised with its volume, opened by path or by a directory entry already
found, and closed.

| Flag | [`CFatFile::Open`] |
|---|---|
| [`FAT_FILE_ACCESS_READ`] | Always set, whatever is asked for. |
| [`FAT_FILE_ACCESS_WRITE`] | The file may be written.  The three flags below set it too. |
| [`FAT_FILE_ACCESS_CREATE`] | A file that isn't there is made, in a directory that is.  Without it, [`FAT_FILE_NOT_FOUND`]. |
| [`FAT_FILE_ACCESS_APPEND`] | The position starts at the file's end. |
| [`FAT_FILE_ACCESS_OVERWRITE`] | The file's clusters are freed and it starts empty. |
| [`FAT_FILE_ACCESS_CREATE_OR_OVERWRITE`], [`FAT_FILE_ACCESS_CREATE_OR_APPEND`] | Two of the above at once: the file is made if it isn't there, and emptied or added to if it is. |

A directory can't be opened ([`FAT_NOT_A_FILE`]).  A file is at most 4 GB: its size and position are 32 bits.

**Reading and writing.**  The file keeps its position and the cluster the position is in.  [`CFatFile::Read`]
returns how many bytes it read, which is fewer than asked for at the file's end.  [`CFatFile::Write`] first takes
the clusters the file needs to reach the write's end, then writes.  An empty file has no cluster at all, and its
directory entry gets its first cluster with its first write.

**Seeking.**  [`CFatFile::Seek`] can't go past the file's end ([`FAT_SEEK_FAILED`]).  It walks the chain on from the
position's cluster when the new position isn't before it, and from the file's first cluster otherwise.  Walking from
the first every time made loading a 700 KB program on the HCP65 follow 104,628 FAT entries.

**Truncating.**  [`CFatFile::Truncate`] ends the file at its position and frees the clusters after it.

**Closing.**  For a file opened to write, [`CFatFile::Flush`] writes the file's cluster to the drive and puts its
size and modify date in its directory entry, in the sector cache.  [`CFatFile::Close`] flushes and frees the
cluster cache.  [`CFatFile::Open`] makes that cache before it looks for the file, so a file that failed to open is
closed too.

### Cluster cache

Each open file has a [`CFatClusterCache`]: a buffer one cluster long, with a flag a sector for whether the sector
has been read and one for whether it was changed.

- A read brings in only the sectors it needs that aren't in the buffer yet, in runs.
- A write copies into the buffer.  A sector it covers only part of is read first, if it is within the file's old
  contents.
- Moving to another cluster writes the changed sectors, in runs, and clears the flags.

The buffer is allocated when the file is opened, unless [`CFatFile::SetCache`] gave the file one first.  The kernal
gives each open file a buffer from its main memory heap that way, so the FAT code doesn't allocate.

### A FAT file as an abstract file

A [`CFatAbstractFile`] wraps an open [`CFatFile`] as a [`CAbstractFile`].  A [`CFileBasic`] or a [`CChunkFile`] given
one reads the FAT file directly.  It doesn't own the file: whoever opened the [`CFatFile`] closes it.  The kernal
loads programs off a card this way.

## Formatting

[`FatFormat`] makes the whole drive one volume.  [`FatFormatPartitioned`] writes a partition table in sector 0 with
one partition, of type `0x0C` (FAT32) or `0x0E` (FAT16), and makes the volume in it.

- **The type.**  Asked for, or chosen: FAT16 for a drive up to 512 MB, and FAT32 above.  FAT12 is never made.
- **The cluster size.**  Asked for in sectors, which is allowed only when the type is asked for too, or taken from a
  table by the drive's size: for FAT32, 512 bytes up to 260 MB, 4 KB up to 8 GB, then 8 KB, 16 KB and 32 KB.  The
  tables are for 512 byte sectors, so a drive with another sector size must be told both the type and the cluster
  size.
- **What is written.**  The boot sector; on FAT32 its copy in sector 6 and the file system information sector in
  sector 1; two FATs; an empty root directory with the volume's label as its first entry.  The zeros are written
  eight sectors at a time, which an SD card takes faster, or one at a time if there is no memory for eight.
- **The label** is at most eleven characters, with no full stop and none a short name can't have, and is written in
  capitals.  Any other returns [`FAT_INVALID_VOLUME_LABEL`].
- **A partitioned volume's clusters** start on a multiple of 64 KB on a drive under 2 GB and of 4 MB on a bigger one,
  so a cluster isn't split between two of an SD card's erase blocks.  What is left before them goes to FAT32's
  reserved sectors, or before a FAT16 volume.

A parameter that doesn't fit returns [`FAT_INVALID_FORMAT_PARAMETERS`]: a cluster size that gives FAT16 too many
clusters or FAT32 too few, or a drive too small.  All this is worked out before anything is written, so a drive that
is refused is left as it was.

The whole of a FAT32 root directory's cluster is cleared, not only its first sector.  A card formatted again would
otherwise show its old root entries once the root directory grew past that sector.

A FAT32 volume's root directory is cluster 3, and cluster 2 is left free.  The code doesn't say why.

## Card images

[`CFatImage`] is for putting many files on a card's image at once: the image is opened and saved once, not once a
file.

- [`CFatImage::Open`] opens the image file as a [`CImageFileDrive`] and mounts its volume.
- [`CFatImage::PutFile`] writes bytes as a file, replacing one that is there.  [`CFatImage::PutDiskFile`] does it
  with a file of this computer, and [`CFatImage::PutDiskFolder`] with a folder and everything in it: its files in
  the order this computer lists them, then its folders.  The folders a file is in are made if they aren't there.
- [`CFatImage::Save`] unmounts the volume, writes the image to the file it came from or to another, and mounts it
  again.  [`CFatImage::Close`] drops what wasn't saved.

The build's card maker makes a program's card with it.

Five functions do one thing to an image file and close it again:

| Function | What it does |
|---|---|
| [`FatPutFileOnImage`], [`FatPutDiskFileOnImage`] | Write one file and save the image. |
| [`FatGetFileFromImage`] | Returns a file's bytes.  The IDE compares a program with the one on its card this way. |
| [`FatGetEntryFromImage`] | Returns a file's or a folder's directory entry: its attributes, size and dates. |
| [`FatGetSpaceFromImage`] | Returns the volume's clusters, how many are free, counted from the FAT, and their size. |

Only the sectors a function needs are read, and only those it changes are written back.

## Printing a volume

[`FatDebug.h`] has functions that show what a volume holds, for tests and for looking at a card.  The Print ones
append to a [`CChars`].  A Dump one prints the same to the console.

| Print | Dump | Shows |
|---|---|---|
| [`PrintRootDirectoryEntries`] | [`DumpRootDirectoryEntries`] | Each entry of the root directory: a short name's with its cluster, size and attributes, and its times if asked; a long name's in its parts. |
| [`PrintRootFatFilenames`] | [`DumpRootFatFilenames`] | The paths of the root directory's files. |
| [`PrintAllFatFilenames`] | [`DumpAllFatFilenames`] | The paths of every file on the volume. |
| [`PrintFatFilenames`] | | The paths of every file under a directory. |
| [`PrintFatDirectories`] | | The paths of every directory under a directory, each after those inside it. |
| [`PrintFATClusters`] | | The FAT's entries for a range of clusters, 16 to a line, under a heading for each sector. |
| [`PrintInterestingFATClusters`] | [`DumpInterestingFATClusters`] | The same for each sector of the FAT whose entries aren't all alike. |
| [`PrintBiosParameterBlock`] | | Nothing: it isn't written. |

`#!text RecurseFindFatFilenames` and [`RecurseFindFatDirectories`] gather the paths into a [`CArrayChars`], and the
first can be told how deep to go.  A path they build can be any length, longer than [`FAT_MAX_PATH`] too: renaming a
directory can make the paths under it so.  A file is listed only if it has the archive attribute, which [`CFatFile`]
gives every file it makes.

## W65C816's assembly

On the W65C816 the reading half of this code is hand-written assembly, about a sixth of the size the compiler makes:
mounting, finding entries, listing directories, opening, seeking, reading, closing, and both caches
([`FatVolumeW65C816.asm`] and its neighbours).  The C++ files leave those functions out when it is used.  The
writing half stays compiled C++.

The assembly reaches the writing half through five functions marked [`FAT_WRITE_ENTRY`], which are never inlined, so
a program can keep the writing half apart from the reading.  The classes' layout comes from [`FatW65C816.inc`],
which a test makes with the compiler and compares with the file.  [Libc65
Design](../../compiler/design/libc65.md#fat16-and-fat32-in-w65c816-assembly) has the sizes and how the two are kept
the same.

## Tests

TestBaseLib's FAT tests run on a [`CMemoryDrive`] or the tests' own sparse drive:

- TestFat32 formats, mounts, makes directories, and writes, seeks, truncates, renames and deletes files.  TestFat16
  does the FAT16 cases: a volume, FAT12 refused, the end of the fixed root directory.
- TestFat32Bugs has a test for each bug found, which fails on the code as it was.
- TestFatStress does random operations against a model, on a drive of 65,600 clusters.
- TestFatFormat, TestFatCache, TestMemoryDrive, TestImageFileDrive and TestFatImageFile test those parts.
- TestFatBench is a benchmark, not a test.

HCP65's TestBaseLib65 runs them compiled for the W65C816, the assembly and the compiled writing half together.

## Not done

These are faults.  Each was seen in a test program on a memory drive, in a debug build, unless it says otherwise.

- **Only the first FAT is written.**  [`FatFormat`] makes two FATs, and taking or freeing a cluster changes the
  first only.  After a file was written the second still showed the file's clusters free.  Another computer that
  trusts the second FAT sees a different volume.
- **A walk of more than 65,535 clusters goes wrong.**  [`CFatFile::Seek`] hands the count to
  [`CFatVolume::SeekByClusterCount`] as 16 bits.  A seek from the start of a file to its cluster 71,680 landed on
  cluster 6,144.  Writing does such a seek, so a file written past 65,535 clusters is written over its own start:
  32 MB with 512 byte clusters, 256 MB with 4 KB ones.
- **One write of more than 32 MB loses data.**  [`CFatClusterCache::Write`] keeps the write's last sector as 16
  bits.  A single [`CFatFile::Write`] of 40 MB returned success with the file's size 40 MB, and everything after the
  first 8 MB was never written.  The same bytes written 1 MB at a time were right.
- **A directory moved to another parent keeps its old `..`.**  [`CFatVolume::Rename`] doesn't change the moved
  directory's own entries, so its `..` still names the directory it came from.

- **A file that is read-only, hidden or system isn't found by its path.**  The search for a path's entry passes
  over entries with those attributes, so such a file can't be opened, deleted or renamed.  A directory holding only
  such files is removed as empty, and their clusters stay taken.
- **Unmount can write where there is no information sector.**  On a FAT32 volume whose boot sector gives 0 for the
  information sector, [`CFatVolume::Unmount`] writes its signatures and free count into the drive's sector 0.  And
  after a mount that failed on the media byte, with the numbers before it reading as FAT32, Unmount still writes
  that sector, on a drive that isn't a volume.
- **A file whose Close failed is still marked open, with its cluster cache freed.**  [`CFatFile::Close`] fails when
  the drive refuses the file's last bytes.  A second Close, or a read or a write, then uses the freed cache: a second
  Close crashed in a test.
- **A full volume keeps what a failed allocation took.**  When [`CFatVolume::AllocateClusters`] runs out, a search
  that started at cluster 2 returns [`FAT_UNKNOWN_ERROR`] with every cluster it took still taken.  One that started
  further on returns [`FAT_INSUFFICIENT_DISK_SPACE`] and frees only the last it took, or, having taken none, the
  file's own last cluster.
- **[`CFatFile::Truncate`] leaves the cluster cache as it was.**  A later flush writes the cached cluster, which
  is now free and may be another file's.
- A volume with 64 KB clusters mounts, and writes to it fail: an offset in a cluster is kept as 16 bits.
- [`FatCodeToString`] names every error as the one after it.
- [`CFatVolume::GetLabel`] gives ten of the label's eleven characters.
- A new name given to [`CFatVolume::Rename`] with no backslash in it loses its first character.
- A name with a byte of 0x80 or more is refused where `char` is signed.
- [`PrintBiosParameterBlock`] has an empty body, so it prints nothing.

Read from the code, not tested:

- [`FatFormat`] writes each sector it makes from a buffer of 512 bytes.  On a drive with bigger sectors, given both
  the type and the cluster size, what follows the buffer on the stack goes to the drive too.  Such a drive can't be
  mounted either.
- [`PrintInterestingFATClusters`] never shows the last sector of the FAT.  It prints a sector when it reaches the
  next.
- [`CFatVolume::Rename`] copies each path's directory into 256 bytes on the stack, and [`CFatVolume::Delete`]
  into 260, without looking at the path's length.  A longer path writes past them.  A path part of exactly 261
  characters overruns [`CFatVolume::GetFileEntry`]'s buffer by a byte, and a created name of 255 characters
  [`CFatFile`]'s name by a byte.  Paths reach these from the programs that use the volume.
- [`CFatVolume::CreateDirectory`] looks back from the path's end for a backslash and doesn't stop at its start, so
  a path with no backslash in it is read before its first character.
- [`CFatClusterCache::Read`] doesn't look at whether the drive read its sectors, so a read that failed returns what
  the buffer held.
- [`CFatFile::Truncate`] and [`CFatFile::AllocateClusters`] mark the file busy and leave it so on some of their
  errors.  Every later call on that file returns [`FAT_FILE_HANDLE_IN_USE`].
- [`CFatVolume::Delete`] and [`CFatVolume::Rename`] don't know which files are open, so nothing stops a file being
  deleted while it is open.

And what isn't there:

- FAT12, exFAT, and sectors bigger than 512 bytes.
- Unicode in names.
- The FAT's clean shutdown and hard error marks ([`FAT32_CLEAN_SHUTDOWN`], [`FAT32_HARD_ERROR`], and FAT16's
  [`FAT16_CLEAN_SHUTDOWN`] and [`FAT16_HARD_ERROR`]) are defined and
  not used, and nothing marks or avoids a bad cluster.
- A volume has one drive and one user: nothing locks it against two threads.
