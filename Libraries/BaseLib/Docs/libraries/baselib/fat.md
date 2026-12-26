# FAT File System

BaseLib reads and writes FAT16 and FAT32 volumes.  It is the HCP65's file system: the kernal reads and writes its SD
cards with it, and the programs on the PC that make and check a card (the build's card maker, the IDE, the emulator)
use the same code on a card's image file.

A volume sits on a drive, which is anything that reads and writes numbered sectors.  This page goes up from there:
the drives, mounting a volume, its two caches, clusters, directories and names, files, formatting, and the helpers
for card images.  The PC's ordinary files are on the [Files](files.md) page.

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
   ([`CFatVolume::FindBiosParameterBlock`]).  A partition that reaches past the drive's end is skipped,
   and so is one whose boot sector or FAT can't be read.
3. It reads the volume's label from the root directory's label entry, or from the boot sector if there is none.
4. On FAT32 it reads the count of free clusters from the file system information sector.

A boot sector is taken as a volume's only if all of these hold, and otherwise the next partition is tried:

- Its sector size and sectors per cluster aren't zero and are powers of two.  The code turns bytes into sectors and
  clusters by shifting, as the HCP65's processors divide in software.
- It has more than 4,084 clusters ([`FAT12_MAX_CLUSTERS`]).  Fewer is FAT12, which isn't supported.
- Its FAT is big enough for its clusters.
- The first byte of its FAT is its media type.

Only sectors of 512 bytes are supported ([`MIN_SECTOR_LENGTH`], [`MAX_SECTOR_LENGTH`]).  The FAT specification allows
none smaller, and reading a directory would run past the end of a sector too small for one entry, so a damaged card that
says it has such sectors is refused.  In sector 0 another size may be a partition table's boot code, so the partitions
are tried all the same, and the mount fails with [`FAT_SECTOR_SIZE_NOT_SUPPORTED`] only if none of them is a volume.  A
volume of up to 65,524 clusters ([`FAT16_MAX_CLUSTERS`]) is FAT16, and a bigger one FAT32.

[`CFatVolume::Unmount`] writes FAT32's free cluster count back, writes every changed sector to the drive and frees the
cache.  If the drive refuses a sector it still frees everything, and returns what failed.  Call it after a mount that
failed too: it frees what the mount made, and writes nothing.

### Free clusters

The volume keeps a count of its free clusters and the cluster to start looking for a free one from.  Taking a cluster
and giving one back keep both up to date.

On FAT32 both start as the file system information sector's ([`SFatFileSystemInfo`]), if its three signatures are
right.  A count there that isn't less than the volume's clusters isn't believed, and every cluster but one is taken as
free instead.

With wrong signatures, and on FAT16, which has no such sector, every cluster but one is taken as free too, and there is
no cluster to start looking from.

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
- else the unlocked slot that has held its sector longest is written to the drive, if it was changed, and used.

Reading a sector that is in the cache doesn't make its slot newer.  The cache grows only when its sectors are locked,
and a volume with nothing locked keeps three sectors.

**Handles and stamps.**  [`CFatInfoSectorCache::ReadSector`] returns an [`SFatCache`]: a pointer to the bytes and
the stamp of the read that put them there.  A slot given to another sector gets a new stamp, so code that kept a
handle across other reads asks whether it is still good ([`CFatVolume::ValidateFatCache`]), and fails with
[`FAT_INVALID_FAT_CACHE`] if it isn't.

**Locks.**  A locked slot isn't given to another sector.  A walk along a directory locks the sector it is in and
unlocks the one it has left, and ending the walk, or starting it again in another directory, unlocks what it still
holds.  A cache killed with a sector still locked makes [`CFatVolume::Unmount`] return [`FAT_NO_CACHE_LOCK`], if
nothing else went wrong.

**Changes.**  A changed sector is marked, and is written when its slot is taken or the cache is flushed.  Nothing
flushes it on its own, so a file written and closed may have its directory entry, or part of its FAT chain, only in the
cache until [`CFatVolume::Flush`] or [`CFatVolume::Unmount`].  The kernal flushes the volume after every call that
changes a card ([The kernal's file system](../../hcp65/design/kernal.md#file-system)).

## Clusters

A file's or a directory's contents are a chain of clusters.  The FAT has an entry a cluster, 2 bytes on FAT16 and 4
on FAT32, holding the number of the next cluster in the chain or the end mark.  An entry of zero is a free cluster.

**Taking clusters** ([`CFatVolume::AllocateClusters`]).  The search starts from the volume's next-free cluster, or
from cluster 2 if it has none, and goes up the FAT.  Each free entry found is linked on to the chain.  At the end of
the FAT it goes round to cluster 2 once.  With clusters still wanted after that the volume is full: the call gives
back those it took and returns [`FAT_INSUFFICIENT_DISK_SPACE`].

**What a new cluster holds.**  A cluster taken for a file still has on the drive what was in it before.  The file never
shows it, as nothing past the file's size can be read, but what reads the drive's sectors can.

A new directory's cluster gets its two own entries, `.` and `..`, and its other sectors are filled with zeros; so is a
cluster added to a full directory.  The zeros are written ([`CFatVolume::ZeroSectors`]), as an SD card's erase needn't
leave any, and a directory ends at the first entry that starts with a 0.

**Copies of the FAT.**  A volume usually has two FATs.  The first is the one read, and a sector changed in it is
written to the same place in each of the others when the sector cache writes it.  A FAT32 volume can say in its boot
sector that its FATs aren't kept the same ([`FAT32_ONE_FAT_WRITTEN`]), and which of them is kept
([`FAT32_FAT_IN_USE`]).  That one is then the only one read and written.

**Giving clusters back** ([`CFatVolume::FreeChain`]).  Each entry of the chain is set to zero, and the free count
goes up by one for each.

**Following a chain** ([`CFatVolume::SeekByClusterCount`]).  A chain only goes forward.  The FAT32 walk reads each
FAT sector once while the chain stays in it.

## Directories and names

A directory is a chain of 32 byte entries ([`SFatRawDirectoryEntry`]).  A FAT16 volume's root directory is not a
chain: it is a fixed run of sectors before the clusters, 512 entries on a volume BaseLib formats.  Searching or listing
a directory ends after 65,536 entries, the most FAT allows, so a damaged directory whose chain goes round has an end.

**Short and long names.**  Every file has a short name: eight characters and three, in capitals.  A name that isn't
one already also gets long name entries, written before the short name's entry, 13 characters each and up to 20 of
them.  Each carries a checksum of the short name it belongs to.

**Making a name** ([`CFatVolume::CreateFATEntry`]).

- The name is refused if it is longer than 255 characters ([`FAT_MAX_FILENAME`]), ends in a full stop, or has a
  control character or one of `" * + , / : ; < = > ? [ \ ] |` ([`ILLEGAL_CHARS`]).  It may start with a full stop.
  Latin-1's control characters are those below a space and 0x80 to 0x9F.
- A name in capitals that fits eight and three is written as its short name's entry only.
- Any other name gets a short name made from it, in capitals and with `_` for each character past ASCII, with `~` and
  a number that no entry of the directory has ([`CFatVolume::GenerateUniqueShortNameWithSuffix`]), and its long name
  entries.  The numbers tried are 0, 1, 2 and on.
- The entries go in the first run of free entries long enough.  A directory with no such run gets another cluster.
  A full FAT16 root directory returns [`FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED`], and a directory can't have more than
  65,535 entries.

**Names are Latin-1**, a byte a character, as the HCP65's fonts are.  A long name on the volume is UTF-16, and a
Latin-1 byte widened to 16 bits is the character's UTF-16, so other computers read the same name.  Two things follow:

- A short name's bytes are in the code page of the computer that reads it, which isn't known, so none past ASCII is
  put in one: `Café.txt` gets `CAF_~0.TXT`.  The byte 0xE5 as a short name's first character would also mark the entry
  deleted.
- A name another computer wrote with a character that isn't in Latin-1, as the euro sign, is listed and found with
  `_` in that character's place.

[`CFatImage`] and its functions, which put the PC's files on an image, take names in UTF-8 and convert them
([`UTF8ToLatin1`]).  They refuse one with any other character.

**Finding a name** ([`CFatVolume::GetFileEntry`]).  A path's parts are separated by backslashes, and it is looked up
a part at a time from the root.  Each part is compared with every entry's long name and short name, whatever the
case, an accented letter's too: `SONG.MOD` finds the entry whose long name is `Song.mod`.  The answer is the raw entry,
and the sector and offset it is at ([`SFatDirectoryEntry`]).

Two things about its answer need care:

- A name that isn't there is not an error.  It returns [`FAT_SUCCESS`] with an entry whose name is empty.
- An empty path, or a backslash alone, is the root directory, and gets an entry made up for it.

Backslashes together count as one.  A path that ends in one, `\GAMES\`, finds the directory's own `.` entry, so it can
be listed.  Removing and renaming refuse it, as the entry they change is the one in the directory's parent.

**Listing a directory.**  [`CFatVolume::FindFirstFATEntry`] and [`CFatVolume::FindNextFATEntry`] walk a directory
through an [`SFatFileSystemQuery`], giving each entry with its long name.  The last one has an empty name.  The query
is killed afterwards, which unlocks its sectors.

**Changing a directory.**

- [`CFatVolume::CreateDirectory`] makes a directory in one that exists.  It returns
  [`FAT_FILENAME_ALREADY_EXISTS`] for a name that is there.
- [`CFatVolume::Delete`] frees a file's clusters, marks its long name entries and then its short name's entry as
  deleted.  A directory is refused ([`FAT_NOT_A_FILE`]), and so is a read-only file ([`FAT_FILE_IS_READ_ONLY`]).
- [`CFatVolume::RemoveDirectory`] removes a directory that has nothing in it but `.` and `..`
  ([`FAT_DIRECTORY_NOT_EMPTY`] otherwise).  It clears the directory attribute in the entry, and then deletes the
  entry as [`CFatVolume::Delete`] does a file's.
- [`CFatVolume::Rename`] makes an entry of the new name, copies the old entry's contents into it and deletes the
  old one.  The new name may be in another directory of the same volume, and a directory moved so has its `..` entry
  changed.  A new name that is there already is refused, and so is moving a directory into itself.

**Dates.**  An entry's create, modify and access dates are set from the clock of the machine the code runs on, in
local time.

- FAT's dates go from 1980 to 2107.  [`FatEncodeDateTime`] writes a time before 1980, as a machine with no clock has,
  as 1 January 1980, and one after 2107 as the last second FAT can hold.
- [`FatSetCreateDateTime`] and [`FatSetModifyDateTime`] put the time now into a raw entry, date and time from one
  reading of the clock.
- An entry's dates are decoded only when asked for ([`FatDecodeDateTime`]), as the HCP65's processors are slow at it.

### Name functions

[`FatFilenameHelper.h`] has the functions [`CFatVolume`] works on names and paths with.  A raw short name is the 11
bytes an entry holds, padded with spaces and with no full stop: `SONG    MOD`.

| Function | Does |
|---|---|
| [`IsIllegalFilename`], [`IsIllegalFilenameCharacter`] | Say whether a name, or one character, is refused. |
| [`GetFatShortNameForEntry`] | Makes a raw short name from a name.  A name that needs long name entries gets its first characters without spaces and full stops, and [`FAT_LFN_GENERATED`] is returned.  Told that long names are off, it returns [`FAT_INVALID_FILENAME`] for such a name. |
| [`GenerateShortNameWithSuffix`] | Writes `~` and a number over the end of a raw short name's first eight characters: 12 makes `LONGNAMETXT` into `LONGN~12TXT`. |
| [`GetFatLongNameForEntry`] | Widens a name's bytes to 16 bits. |
| [`CopyLongFilenameIntoString`] | Narrows a long name back into a `char` buffer, a character that isn't in Latin-1 to `_`.  It copies nothing if the buffer holds an empty text already. |
| [`ConvertFATShortInternalNameInto8Dot3Format`] | Writes a raw short name as text: `SONG.MOD`. |
| [`ConstructFatLongFileNameFromShortName`] | The same in 16 bit characters, with the name, the extension or both in lower case if asked. |
| [`CompareFatShortName`], [`CompareFatLongName`] | Say whether two raw short names are the same bytes, and whether two long names are the same whatever the case (two empty ones aren't).  Both are true for a match, and neither gives an order. |
| [`MatchesFatFileName`] | Compares one part of a path with an entry's long and short names.  An empty part is the `.` entry's. |
| [`StepPathOverSlash`] | Steps past the backslashes a path starts with. |
| [`ParsePathAndFilename`] | Splits a path at its last backslash: `\dir\f.txt` into `\dir` and `f.txt`.  A path with no backslash is all file name. |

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

A directory can't be opened ([`FAT_NOT_A_FILE`]), nor a read-only file to be written ([`FAT_FILE_IS_READ_ONLY`]).  The
path of a file to be made must have a backslash in it: `\NEW.TXT` makes a file in the root directory, and `NEW.TXT`
returns [`FAT_INVALID_PATH`].  A file is at most 4 GB: its size and position are 32 bits.

**Reading and writing.**  The file keeps its position and the cluster the position is in.  [`CFatFile::Read`]
returns how many bytes it read, which is fewer than asked for at the file's end.  [`CFatFile::Write`] first takes
the clusters the file needs to reach the write's end, then writes.  An empty file has no cluster at all, and its
directory entry gets its first cluster with its first write.

**Seeking.**  [`CFatFile::Seek`] can't go past the file's end ([`FAT_SEEK_FAILED`]).  It walks the chain on from the
position's cluster when the new position isn't before it, and from the file's first cluster otherwise.  Walking from
the first every time would follow 104,628 FAT entries to load a 700 KB program on the HCP65.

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
gives each open file a buffer from its main memory heap that way, so the FAT code doesn't allocate one.  The two arrays
of flags are allocated at each open all the same.

### A FAT file as an abstract file

A [`CFatAbstractFile`] wraps an open [`CFatFile`] as a [`CAbstractFile`].  A [`CFileBasic`] or a [`CChunkFile`] given
one reads the FAT file directly.  It doesn't own the file: whoever opened the [`CFatFile`] closes it.  The kernal
loads programs off a card this way.

## Formatting

[`FatFormat`] makes the whole drive one volume.  [`FatFormatPartitioned`] writes a partition table in sector 0 with
one partition, of type `0x0C` (FAT32) or `0x0E` (FAT16), and makes the volume in it.

- **The type.**  Asked for, or chosen: FAT16 for a drive up to 512 MB, and FAT32 above.  FAT12 is never made.
- **The cluster size.**  Asked for in sectors, which is allowed only when the type is asked for too, or taken from a
  table by the drive's size: for FAT32, 512 bytes up to 260 MB, 4 KB up to 8 GB, then 8 KB, 16 KB and 32 KB.
- **What is written.**  The boot sector; on FAT32 its copy in sector 6 and the file system information sector in
  sector 1; two FATs; an empty root directory with the volume's label as its first entry.  The zeros are written
  eight sectors at a time, which an SD card takes faster, or one at a time if there is no memory for eight.
- **The label** is at most eleven characters, all of them ASCII, with no full stop and none a short name can't have,
  and is written in capitals.  Any other returns [`FAT_INVALID_VOLUME_LABEL`].
- **A partitioned volume's clusters** start on a multiple of 64 KB on a drive under 2 GB and of 4 MB on a bigger one,
  so a cluster isn't split between two of an SD card's erase blocks.  What is left before them goes to FAT32's
  reserved sectors, or before a FAT16 volume.

What doesn't fit returns [`FAT_INVALID_FORMAT_PARAMETERS`]:

- A cluster size that isn't a power of two from 1 to 128 sectors.
- One that gives FAT16 too many clusters or FAT32 too few.
- A drive too small.  With no cluster size asked for, that is one of 4.1 MB or less, or of 32.5 MB or less when FAT32
  is asked for.

A drive whose sectors aren't 512 bytes, which couldn't be mounted, returns [`FAT_SECTOR_SIZE_NOT_SUPPORTED`].  All this
is worked out before anything is written, so a drive that is refused is left as it was.

The whole of a FAT32 root directory's cluster is cleared, not only its first sector.  A card formatted again would
otherwise show its old root entries once the root directory grew past that sector.

A FAT32 volume's root directory is cluster 3, and cluster 2 is left free.  The code doesn't say why.

## Card images

[`CFatImage`] is for putting many files on a card's image at once: the image is opened and saved once, not once a
file.

- [`CFatImage::Open`] opens the image file as a [`CImageFileDrive`] and mounts its volume.
- [`CFatImage::PutFile`] writes bytes as a file, replacing one that is there.  [`CFatImage::PutDiskFile`] does it
  with a file of the PC's, and [`CFatImage::PutDiskFolder`] with a folder and everything in it: its files in the order
  [`CFileUtil`] lists them, then its folders.  The folders a file is in are made if they aren't there.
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
| [`PrintBiosParameterBlock`] | | The volume's layout, a line a number: its sector and cluster sizes, where its FATs and its data start, and how many there are of each. |

`#!text RecurseFindFatFilenames` and [`RecurseFindFatDirectories`] gather the paths into a [`CArrayChars`].  A path they
build can be any length, longer than [`FAT_MAX_PATH`] too: renaming a directory can make the paths under it so.  A file
is listed only if it has the archive attribute, which [`CFatFile`] gives every file it makes.

## W65C816's assembly

On the W65C816 the reading half of this code is hand-written assembly, about a sixth of the size the compiler makes:
mounting, finding entries, listing directories, opening, seeking, reading, closing, and both caches
([`FatVolumeW65C816.asm`] and its neighbours).  The C++ files leave those functions out when it is used.  The
writing half stays compiled C++.

Five functions of the writing half are marked [`FAT_WRITE_ENTRY`], so that they are never inlined and a program can
keep the writing half apart from the reading:

- The assembly calls three: [`CFatVolume::CreateFATEntry`] and [`CFatVolume::FreeDirectoryEntry`] as a file is opened,
  and [`CFatFile::Flush`] as one is closed.
- A program calls two: [`CFatFile::Write`] and [`CFatFile::Truncate`].

### Size and speed

The assembly is for the HCP65's kernal, which reads its SD card with it and has little room.  A unit's compiled C++
and the assembly in its place, when the whole of each was assembly (2026-10-31):

| C++ | Compiled | Assembly |
|---|---|---|
| `FatVolume.cpp` | 63.9KB | [`FatVolumeW65C816.asm`], 10.2KB |
| `FatFile.cpp` | 11.4KB | [`FatFileW65C816.asm`], 2.9KB |
| `FatFilenameHelper.cpp` | 6.2KB | [`FatFilenameHelperW65C816.asm`], 1.5KB |

The writing half has since gone back to compiled C++, 31,952 bytes from `FatVolume.cpp` and 2,964 from `FatFile.cpp`
(Release), which leaves 5.9KB in [`FatVolumeW65C816.asm`] and 2.3KB in [`FatFileW65C816.asm`].  The caches are in
assembly too ([`FatInfoSectorCacheW65C816.asm`], [`FatClusterCacheW65C816.asm`]).  [`FatCommon.cpp`], [`FatTime.cpp`],
[`FatFormat.cpp`], [`FatDebug.cpp`] and [`FatAbstractFile.cpp`] are small and stay C++.

The assembly is slower in cycles than the compiled C++: TestFatBench 287M against 268M, TestFat32 17.6G against 14.4G
(2026-10-31).  It was written for its size, not for speed.

### Keeping the two the same

- The public functions keep their C++ names and calling convention, so C++ calls them unchanged; the protected ones
  are helpers inside the file.  Each file is one section (sections can land in different banks, and `jsr` and
  branches stay in a bank), and its functions share one frame layout, so the helpers find `this`, the cached sector
  and their scratch in the same places.
- The classes' layout comes from [`FatW65C816.inc`], which HCP65's TestFatW65C816Layout makes with the W65C816
  compiler itself, by running a program of [`offsetof`] and `sizeof`, and compares with the checked-in file.
- [`SFatCache`]'s methods are inline in the header: as calls into the assembly they made the C++ that used them 2KB
  bigger.

### Reading a file fast

These took the HCP65 from 349M cycles, from reset to modplay's sound, to 85M (2026-11-05).  Loading the 718,721 byte
executable was most of the time.

| Change | Cycles |
|---|---|
| Before | 349M |
| CRC7 by table | 332M |
| The SD card's bit-banging in assembly ([`Kernal/KernalSDCard.asm`]) | 288M |
| Seek walks on from the position's cluster when it is known and not past the target | 160M |
| An SD card image with 4KB clusters | 142M |
| CMD18 multi-block reads, DMA straight to the destination, files read straight into the process | 85M |

The forward seek is in both the C++ and [`FatFileW65C816.asm`] (`SeekTo`).  The position's cluster is
ambiguous only at the end of a file that fills its last cluster; then the walk starts from the first.

### Reading in assembly, writing in C++

The assembly has what booting and reading need.  The kernal keeps the code it seldom runs in main memory (`OS3.SYS`),
and the writing half goes there: allocating and freeing clusters, creating, updating and freeing entries, writing,
flushing and truncating a file, mkdir, delete and rename.

`FatVolume.cpp` and `FatFile.cpp` leave out, each in its own `#ifndef __W65C816_ASSEMBLY__`, only the functions the
assembly has.  The protected C++ functions the writing half calls are compiled with it; the assembly's are local labels,
so nothing clashes.

The boot loader only reads.  It defines the three functions of the writing half that the assembly calls itself, each
refusing, so the writing half isn't linked into it.

## Tests

TestBaseLib's FAT tests run on a [`CMemoryDrive`] or the tests' own sparse drive:

- TestFat32 formats, mounts, makes directories, and writes, seeks, truncates, renames and deletes files.  TestFat16
  does the FAT16 cases: a volume, FAT12 refused, the end of the fixed root directory.
- TestFat32Bugs tests the cases that have gone wrong: reads and writes that end on a cluster's boundary, long names
  across clusters, big directories.
- TestFatFaults, in the same file, has the same kind of test on volumes of few enough clusters to simulate.
- TestFatStress does random operations against a model, on a drive of 65,600 clusters.
- TestFatFormat, TestFatCache, TestMemoryDrive, TestImageFileDrive and TestFatImageFile test those parts.
- TestFatBench is a benchmark, not a test.

HCP65's TestBaseLib65 runs TestFatCache, TestFat16, TestFatFaults, TestFatFormat and TestMemoryDrive compiled for the
W65C816, the assembly and the compiled writing half together.  The others take too many instructions to simulate, or
need an image file on the PC.

## Not done

[`CFatVolume::Delete`] and [`CFatVolume::Rename`] don't know which files are open.  A file deleted while it is open
goes on writing to clusters that may be another file's by then, and one renamed goes on writing its size and dates to
the directory entry it had.  Whoever calls them checks first that the file isn't open, as the HCP65's kernal does for
its programs.

What isn't there:

- FAT12, exFAT, and sectors of other than 512 bytes.
- Clusters of 64 KB on the W65C816, where a size is 16 bits: such a volume mounts, and its files can't be read or
  written.
- Characters in names that aren't in Latin-1.
- The FAT's clean shutdown and hard error marks ([`FAT32_CLEAN_SHUTDOWN`], [`FAT32_HARD_ERROR`], and FAT16's
  [`FAT16_CLEAN_SHUTDOWN`] and [`FAT16_HARD_ERROR`]).  They are defined and not used, and nothing marks or avoids a
  bad cluster.
- A volume has one drive and one user: nothing locks it against two threads.

What could be looked into:

- Why the FAT assembly is slower than the compiled C++: profiles were taken (`TEST_PROJECT65_PROFILE`) but
  not analysed, and the assembly has no line table, so its time lands in its callers.  `TEST_PROJECT65_CPP=1` builds
  the C++ to compare.
- A cluster map for seeks, if useful (it must fit the ROM and be in both the C++ and the assembly).
