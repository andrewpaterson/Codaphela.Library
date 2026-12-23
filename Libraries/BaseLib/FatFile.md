## [`SFatFile`]

An open FAT file's state: its directory entry, size, position and flags.  [`CFatFile`] has one (msFile) and nothing
else uses the struct.  The W65C816's assembly reaches these fields at the offsets in [`FatW65C816.inc`].

### [`SFatFile::sDirectoryEntry`]

A copy of the file's directory entry as it was when the file was opened, with the sector and offset it is at.  The
file writes its size and dates into the copy's raw entry and copies that over the entry on the volume
([`CFatFile::Flush`]).  The first cluster is read from the raw entry here, and
[`CFatVolume::UpdateDirectoryEntry`] writes it here when a file with no cluster gets its first.

### [`SFatFile::uiFileSize`]

The file's size in bytes.  A write past the end raises it at once; the directory entry gets it when the file is
flushed or closed.

### [`SFatFile::uiFilePosition`]

The position: the offset in the file of the next byte to read or write.  It is never past the size.

### [`SFatFile::uiFilePositionCluster`]

The cluster of the volume that holds the byte at the position, so a read or write starts without walking the
file's chain.  It is 0 for a file with no cluster.  At the end of a file that fills its last cluster it is that
last cluster, or the one after it if a write has added one.

### [`SFatFile::bBusy`]

Whether a call is working on the file.  Each call sets it while it works, and a call that finds it set returns
[`FAT_FILE_HANDLE_IN_USE`].  It is a plain flag, not a lock: it keeps no second thread out.  Some error returns of
[`CFatFile::Truncate`] and [`CFatFile::AllocateClusters`] leave it set.

### [`SFatFile::uiMagic`]

[`FAT_OPEN_HANDLE_MAGIC`] while the file is open, 0 after [`CFatFile::Init`] and after a close.  Most calls return
[`FAT_INVALID_HANDLE`] without it.

### [`SFatFile::uiAccessFlags`]

The flags the file was opened with, with [`FAT_FILE_ACCESS_READ`] always added, and [`FAT_FILE_ACCESS_WRITE`] added
when creating, appending or overwriting was asked for.  A close doesn't clear them.

## [`CFatFile`]

One open file on a FAT volume.  It reads and writes the file's bytes at a position, and can move the position, cut
the file off at it and lengthen the file by writing past its end.  It knows the file by its directory entry and
finds the file's clusters through the volume's FAT ([`CFatVolume`]).

It is driven so:

1. Init, with the mounted volume.  SetCache after it, by a caller that has a buffer for the cluster cache.
2. Open, with a path and access flags, or with a directory entry from a listing.
3. Read, Write, Seek, Truncate, Flush.
4. Close.  Close a file whose Open by path failed too: Open makes the cluster cache before it checks anything.

The access flags are [`FAT_FILE_ACCESS_READ`], [`FAT_FILE_ACCESS_WRITE`], [`FAT_FILE_ACCESS_CREATE`] (make the file if
it isn't there), [`FAT_FILE_ACCESS_APPEND`] (start at the end) and [`FAT_FILE_ACCESS_OVERWRITE`] (empty the file
first).  Every open file can be read.

Where the bytes go:

- The file's contents go through its own cache of one cluster ([`CFatClusterCache`]), which reads and writes the
  drive's sectors itself.  Written bytes reach the drive when the file moves to another cluster, is flushed or is
  closed.
- The file's size and dates, and the FAT's entries for the clusters it takes and frees, are changed in the
  volume's sector cache.  They reach the drive when that cache writes the sector, at [`CFatVolume::Flush`] or
  [`CFatVolume::Unmount`] at the latest.  A file that was closed is so not yet whole on the drive.

Limits:

- A file is at most 4 GB: the size and position are 32 bits.  Write doesn't check that the position and the length
  together stay under that.
- A walk along more than 65,535 clusters goes wrong (Seek, Truncate).
- On a volume with clusters of 64 KB, which mounts, every read returns no bytes and every write fails: the file
  and its cluster cache keep offsets in a cluster in 16 bits.
- The volume doesn't know which files are open.  Two files opened on the same entry each keep their own size and
  cache, and [`CFatVolume::Delete`] and [`CFatVolume::Rename`] change an open file's entry under it.
- Nothing here locks: one thread at a time uses a volume and its files.
- This is a bug: a Close that fails leaves the file marked open with its cluster cache freed, so another Close, or a
  Read or Write, uses the freed cache.  A second Close crashed in a test.

On the W65C816 the reading half is hand-written assembly ([`FatFileW65C816.asm`]): Init, both Opens,
CalculateFirstCluster, Seek, Read, Close, Size, Tell, IsBusy and GetAccessFlags.  The C++ bodies of those are
left out there, and the rest, the writing, is compiled.  The sections below describe the C++.

[`CFatImage`] writes a file onto a card's image with one, [`CFatAbstractFile`] makes one an [`CAbstractFile`], and
HCP65's kernal has one for every file a program has open.

### [`CFatFile::msFile`]

The open file's state: its entry, size, position and flags ([`SFatFile`]).

### [`CFatFile::mpcVolume`]

The volume the file is on, as Init was given it.  The file doesn't own it.

### [`CFatFile::mcCache`]

The cache of the one cluster the file is reading or writing.  Init clears it, Open initialises it and Close kills it.

### [`CFatFile::mszName`]

The name Open found or made: the short name, as `NAME.EXT`, of a file that was there, and the name as given of one
that was made.  Opening by an entry doesn't set it.  Only GetShortFileName reads it.

### [`CFatFile::mpuiCache`]

The buffer SetCache gave for the cluster cache, or NULL for the cache to allocate its own.

### [`CFatFile::Init`]

Sets the file's state to zeros, which marks it not open, remembers pcVolume, sets the buffer SetCache gives to NULL,
and clears the cluster cache, so that a Close of a file that was never opened frees nothing.

- `pcVolume`: the mounted volume the file is on.  It must stay mounted while the file is used.

### [`CFatFile::SetCache`]

Sets the buffer the next Open gives the cluster cache to hold its cluster in.  Without it, or with NULL, the cache
allocates the buffer with `#!text malloc`.  HCP65's kernal allocates the file and the buffer in one block and
calls this.

- `puiCache`: a buffer of the volume's cluster size ([`CFatVolume::GetClusterSize`]), which must stay until the
  file is closed.  The file doesn't free it.

### [`CFatFile::Open`]

Opens the file.  Both overloads initialise the cluster cache first, so the file must not be open already: the
cache it had would be lost.

With a path, it clears the name it keeps, looks the path up ([`CFatVolume::GetFileEntry`]), and:

- If the path names an entry, opens that entry (OpenFileByEntry).  [`FAT_FILE_ACCESS_CREATE`] changes nothing
  then.
- If it names none and [`FAT_FILE_ACCESS_CREATE`] is set, looks the path's directory up and writes a new, empty
  entry in it with the archive attribute ([`CFatVolume::CreateFATEntry`]), then opens that without
  [`FAT_FILE_ACCESS_APPEND`].  The directories on the way are not made.

With an entry (psEntry, as a listing or [`CFatVolume::GetFileEntry`] filled it in), it opens that entry and doesn't
read the volume's directories at all.  The entry is copied.

This is a bug: making a file whose name is 255 characters copies the name and its ending 0 into the 255 bytes of
the name kept, one byte past them.

- `szFilename`: the file's path on the volume, its parts separated by backslashes, starting with one.
- `uiAccessFlags`: the access flags.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_FILENAME`] for no path, one longer than [`FAT_MAX_PATH`], or one to make
  that ends in a backslash; [`FAT_FILE_NOT_FOUND`] if the path names nothing and isn't to be made;
  [`FAT_INVALID_PATH`] for a path to make with no backslash in it; [`FAT_DIRECTORY_DOES_NOT_EXIST`] if the directory
  to make it in isn't there; [`FAT_NOT_A_FILE`] for a directory; otherwise what making the entry, emptying the file
  or seeking to its end returned.

### [`CFatFile::Close`]

Flushes the file, writes the cluster cache's changed sectors to the drive, marks the file not open and kills the
cluster cache.  The file's size and dates are then in the volume's sector cache, not yet on the drive:
[`CFatVolume::Flush`] writes them.

A file that isn't open has its cluster cache killed all the same, which frees what an Open by path that failed had
made.  On a file that was only initialised there is nothing to free.

If the flush fails, the bytes not yet on the drive are lost: the cache is killed and the file stays marked open.
This is a bug.  Calling Close again, or reading or writing the file, then uses the killed cache through NULL
pointers: a second Close crashed in a test.  After a Close that failed, Init the file before using it again.

- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_HANDLE`] if the file isn't open; [`FAT_FILE_HANDLE_IN_USE`] if it is
  marked busy, with nothing done; or what Flush returned, [`FAT_CANNOT_WRITE_MEDIA`] if the drive didn't take the
  file's last bytes.

### [`CFatFile::Write`]

Writes uiLength bytes at the position and moves the position past them.  If they reach past the file's end it
first adds the clusters they need to the file's chain (PotentiallyAllocateClusters), and the size grows as the
bytes go in (WriteIntoExistingClusters).  The bytes go into the cluster cache, which writes a cluster's changed
sectors to the drive when the file leaves it.  A length of 0 changes nothing.

On a volume without room the clusters can't be added and nothing is written; see
[`CFatVolume::AllocateClusters`] for what the volume loses then.  One write of more than 32 MB loses data
([`CFatClusterCache::Write`]).

- `puiSource`: the bytes to write.
- `uiLength`: how many.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_HANDLE`] if the file isn't open;
  [`FAT_FILE_NOT_OPENED_FOR_WRITE_ACCESS`]; [`FAT_FILE_HANDLE_IN_USE`]; [`FAT_INVALID_PARAMETERS`] for a length over
  4 GB; [`FAT_CANNOT_WRITE_MEDIA`] if the cluster cache couldn't read or write the drive; otherwise what adding
  the clusters or reading the FAT returned.

### [`CFatFile::Read`]

Reads up to length bytes from the position into puiDestination and moves the position past them.  It stops at the
file's end, so it reads fewer bytes there, and none at the end or from an empty file, which is not an error.

- `puiDestination`: where the bytes go.
- `length`: how many bytes to read.  More than 4 GB is taken as 4 GB.
- `puiBytesRead`: set to how many bytes were read.  Pass a real pointer: when there is nothing to read it is
  written through without a check for NULL.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_HANDLE`] if the file isn't open; [`FAT_FILE_HANDLE_IN_USE`];
  [`FAT_CANNOT_READ_MEDIA`] if the cluster cache failed; or what reading the FAT returned.

### [`CFatFile::Seek`]

Moves the position, and finds the cluster of the volume the new position is in by walking the file's chain in
the FAT.  A chain only goes forward, so it walks on from the position's cluster if the new position isn't before
it, and from the file's first cluster otherwise.  The position can't be put past the file's end.

This is a bug: the number of clusters to walk is cut to 16 bits, so a walk of more than 65,535 clusters ends on the
wrong cluster, and what is read or written next is another part of the file.  A file written from its start past
65,535 clusters so writes over its own start.

- `uiOffset`: with [`FAT_SEEK_START`] the new position; with [`FAT_SEEK_CURRENT`] how far forward of the position
  it is; with [`FAT_SEEK_END`] how far before the file's end.
- `eMode`: which of the three.
- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_HANDLE`] if the file isn't open; [`FAT_FILE_HANDLE_IN_USE`];
  [`FAT_SEEK_FAILED`] for a position past the end or a mode that isn't one of the three, with the position
  unchanged; [`FAT_CORRUPTED_FILE`] if the chain ended before the cluster or couldn't be read.

### [`CFatFile::Flush`]

Calls FlushCacheUpdateAccess if the file is open to write, which writes the cluster cache's changed sectors to
the drive and the file's size and dates into its directory entry in the volume's sector cache.  A file open only
to read has nothing to flush.  The entry isn't on the drive until the volume's sector cache writes it
([`CFatVolume::Flush`]).

- Returns: [`FAT_SUCCESS`]; [`FAT_INVALID_HANDLE`] if the file isn't open; [`FAT_FILE_HANDLE_IN_USE`];
  [`FAT_CANNOT_WRITE_MEDIA`] if the drive didn't take the cluster cache's sectors; [`FAT_CANNOT_READ_MEDIA`] if the
  entry's sector couldn't be read.

### [`CFatFile::Truncate`]

Cuts the file off at the position: sets the size to the position and frees the clusters after the one the last
byte kept is in ([`CFatVolume::FreeChain`]), marking that one the end of the chain.  At position 0 it frees every
cluster and clears the entry's first cluster and size ([`CFatVolume::FreeDirectoryEntry`]).  The directory entry
gets the new size when the file is flushed or closed.

It has four faults:

- This is a bug: it doesn't empty the cluster cache.  If the cache holds a freed cluster with changed sectors, the
  file's next flush or close writes them to that cluster, which by then may be another file's.
- It leaves the file marked busy on every error return after the first, and every later call on the file then
  returns [`FAT_FILE_HANDLE_IN_USE`].
- It checks only that the file was opened to write, not that it is open or not busy, so it acts on a file that
  was closed.
- At a position on a cluster boundary it walks from the file's first cluster with a count cut to 16 bits, as
  Seek does.

- Returns: [`FAT_SUCCESS`]; [`FAT_FILE_NOT_OPENED_FOR_WRITE_ACCESS`]; or what reading or writing the FAT returned.

### [`CFatFile::Tell`]

Returns the position.

- Returns: the offset in the file of the next byte to read or write.

### [`CFatFile::Size`]

Returns the file's size in bytes, with what has been written since it was opened.

### [`CFatFile::IsBusy`]

Whether the file is marked busy, as it is inside a call and after one of the error returns that leave it so.
Nothing calls it.

### [`CFatFile::GetVolume`]

Returns the volume Init was given.  HCP65's kernal asks each open file for it when a volume is unmounted.

### [`CFatFile::GetAccessFlags`]

Returns the access flags the file was opened with and those Open added.  HCP65's kernal checks
[`FAT_FILE_ACCESS_WRITE`] in them before it writes.

### [`CFatFile::AllocateClusters`]

Lengthens the file's chain of clusters so that it has room for bytes bytes, without changing the file's size.  It
counts the clusters the file has (CounterClustersInFile), and if more are needed has the volume add them after the
last one ([`CFatVolume::AllocateClusters`], which also erases them) and, for a file that had none, write the first
into the directory entry ([`CFatVolume::UpdateDirectoryEntry`]).  Write calls it; a caller can too, to take a
file's room before writing it.

It leaves the file marked busy if the chain couldn't be counted, and every later call on the file then returns
[`FAT_FILE_HANDLE_IN_USE`].

- `bytes`: the size the file is to have room for.
- Returns: [`FAT_SUCCESS`], also when the file has the room already; [`FAT_INVALID_HANDLE`];
  [`FAT_FILE_HANDLE_IN_USE`]; otherwise what the volume returned, [`FAT_INSUFFICIENT_DISK_SPACE`] or
  [`FAT_UNKNOWN_ERROR`] when it has no room.

### [`CFatFile::CalculateFirstCluster`]

Returns the file's first cluster, read from its directory entry: both words on a FAT32 volume, the low word on
FAT16.

- Returns: the cluster, or 0 for a file with none.

### [`CFatFile::OpenFileByEntry`]

Marks the file open on psEntry: copies the entry, takes its size, sets the flags and the magic, and puts the
position's cluster on the file's first.  Then, by the flags:

- With [`FAT_FILE_ACCESS_APPEND`], seeks to the end.
- Otherwise with [`FAT_FILE_ACCESS_OVERWRITE`], frees the file's clusters and clears its size
  ([`CFatVolume::FreeDirectoryEntry`]), leaving an empty file.
- Otherwise sets the position to 0.

It adds [`FAT_FILE_ACCESS_READ`] to the flags, and [`FAT_FILE_ACCESS_WRITE`] if they have create, append or
overwrite.

- Returns: [`FAT_SUCCESS`]; [`FAT_NOT_A_FILE`] if the entry is a directory, with the file not marked open; or what
  the seek or the freeing returned, with the file marked not open again.

### [`CFatFile::FatFileGetUniqueId`]

Returns the file's first cluster, as CalculateFirstCluster does.  Nothing calls it.

### [`CFatFile::WriteIntoExistingClusters`]

Copies uiBytesRemaining bytes from puiSource into the file's clusters from the position on, a cluster at a time
through the cluster cache ([`CFatClusterCache::Write`]), following the chain from one cluster to the next.  It
moves the position, raises the size when the position passes it, and marks the file busy while it works.  The
clusters must be in the chain already: Write has added them.

It tells the cache how much of the cluster the file had before, the whole of it or up to the file's end in the
last one, so the cache reads a sector from the drive only where bytes that were there must be kept.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_WRITE_MEDIA`] if the cache failed; or what reading the FAT returned.

### [`CFatFile::IsFat32Volume`]

Whether the file's volume is FAT32, where a directory entry's first cluster has a high word.

### [`CFatFile::ReadFromClusters`]

Copies up to uiBytesRemaining bytes from the file's clusters into puiDestination from the position on, a cluster at
a time through the cluster cache ([`CFatClusterCache::Read`]), following the chain.  It moves the position, stops
at the file's size, and marks the file busy while it works.  It reads nothing, and sets *puiBytesRead to 0, if the
file is empty, has no cluster or is at its end.

- `puiBytesRead`: set to how many bytes were copied, also when it fails part of the way.
- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_READ_MEDIA`] if the cache failed; or what reading the FAT returned.

### [`CFatFile::StepToClusterOfPosition`]

Moves the position's cluster on to the next in the chain if the position is on a cluster boundary before the
file's end.  A read or write that ends exactly at a cluster's end calls it, so the position's cluster is the one
the next byte is in, as Seek leaves it.

- Returns: [`FAT_SUCCESS`], or what reading the FAT returned.

### [`CFatFile::FlushCacheUpdateAccess`]

Writes the cluster cache's changed sectors to the drive.  Only once they are there does it write the file's size, the
time now as its modify date and time, and that date as its access date into its raw entry, and copy the raw entry over
the file's entry in the volume's sector cache, marking that sector changed.  So an entry never gives a size whose
bytes the drive refused.

- Returns: [`FAT_SUCCESS`]; [`FAT_CANNOT_WRITE_MEDIA`] if the drive didn't take the cluster's sectors, with the entry
  as it was; [`FAT_CANNOT_READ_MEDIA`] if the entry's sector couldn't be read.

### [`CFatFile::GetShortFileName`]

Returns the name Open kept, which is the short name only for a file that was there already.  Nothing calls it.

- Returns: the name, or "<NOT YET SET>" if there is none.

### [`CFatFile::ValidateCanRead`]

Checks that the file is open and not busy.

- Returns: [`FAT_SUCCESS`], [`FAT_INVALID_HANDLE`] or [`FAT_FILE_HANDLE_IN_USE`].

### [`CFatFile::ValidateCanWrite`]

Checks that the file is open, was opened to write and is not busy.

- Returns: [`FAT_SUCCESS`], [`FAT_INVALID_HANDLE`], [`FAT_FILE_NOT_OPENED_FOR_WRITE_ACCESS`] or
  [`FAT_FILE_HANDLE_IN_USE`].

### [`CFatFile::PotentiallyAllocateClusters`]

Makes room for a write of uiLength bytes at the position: if it would reach past the file's size, calls
AllocateClusters for the position and the length together, then seeks to the position again, which finds the
position's cluster when the file had none or stood at the end of its last.

- Returns: [`FAT_SUCCESS`], or what AllocateClusters or Seek returned.

### [`CFatFile::CounterClustersInFile`]

Counts the clusters in the chain that starts at uiFirstCluster, by following it through the FAT to its end.

- `puiClustersInFile`: set to how many clusters the chain has, 0 for a first cluster of 0.
- `puiPreviousCluster`: set to the chain's last cluster, or the volume's end of chain mark if it has none.
- Returns: [`FAT_SUCCESS`], or what reading the FAT returned, with neither set.

### [`CFatFile::CalculateSeekPosition`]

Works out the position a seek asks for: uiOffset itself from the start, the position plus uiOffset from the
current position, or the size less uiOffset from the end.  It doesn't check the result against the size; Seek
does.

- `puiBytePositionInFile`: set to the position, or 0 for a mode that isn't one of the three.
- Returns: [`FAT_SUCCESS`], or [`FAT_SEEK_FAILED`] for such a mode.
