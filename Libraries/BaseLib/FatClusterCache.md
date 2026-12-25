## [`SClusterCache`]

The cluster a FAT cluster cache holds: its number, bytes and sector flags.  [`CFatClusterCache`] has one
(msCluster), and nothing else uses it.  Its protected methods take a pointer to one, though they are only ever
given the cache's own.

The W65C816's assembly reaches these fields at the offsets in [`FatW65C816.inc`].

### [`SClusterCache::uiCluster`]

The number of the cluster the buffer holds, or [`NO_CLUSTER_CACHED`] when it holds none.
[`CFatClusterCache::Read`] and [`CFatClusterCache::Write`] set it when they are given another cluster, and
[`CFatClusterCache::Invalidate`] sets it to NO_CLUSTER_CACHED.

### [`SClusterCache::uiClusterFirstSector`]

The drive's number for the cluster's first sector, set with uiCluster.  The cache adds a sector's index in the
cluster to it to read or write that sector.

### [`SClusterCache::pvCache`]

The buffer: one cluster's bytes.  [`CFatClusterCache::Init`] allocates it, or takes the one it is given, and
[`CFatClusterCache::Kill`] frees it only if Init allocated it.

### [`SClusterCache::pbCachedSectors`]

A bit a sector of the cluster: set when the buffer holds that sector's bytes, read from the drive or written by
the file.  Sector i is bit (i & 7) of byte i >> 3.  The bytes of a sector whose bit is clear are zeros.

### [`SClusterCache::pbDirtySectors`]

A bit a sector of the cluster: set when the buffer's bytes for that sector were written by the file and haven't
gone to the drive.  [`CFatClusterCache::Flush`] writes those sectors and clears every bit.

## [`CFatClusterCache`]

An open FAT file's cache of the one cluster it is reading or writing.  It is a buffer one cluster long, with a flag
a sector for whether the buffer holds the sector and one for whether the file changed it.  A file's contents go
through it and never through the volume's sector cache ([`CFatInfoSectorCache`]), which is for the FAT and the
directories.

The cache knows the drive and the sizes, and nothing of the volume or the file.  [`CFatFile`] works out which
cluster its position is in and where that cluster's sectors are, and gives both with every call:

- [`CFatFile::Open`] calls Init with the volume's drive, its cluster and sector sizes, and the buffer
  [`CFatFile::SetCache`] gave the file, if it gave one.
- [`CFatFile::ReadFromClusters`] calls Read once a cluster, and [`CFatFile::WriteIntoExistingClusters`] calls Write
  once a cluster.  Each takes the cluster's number, its first sector, an offset in the cluster, how many bytes are
  wanted, and where the file's contents end in that cluster.  Each takes what it did off the count, so the file
  knows what is left for the next cluster.
- A Read or Write for another cluster than the one held writes the changed sectors to the drive and empties the
  buffer first (FlushAndInvalidate).
- [`CFatFile::Flush`] and [`CFatFile::Close`] call Flush, and Close then calls Kill.  Kill doesn't flush.

Only the sectors needed are read.  A Read brings in the sectors it covers that the buffer doesn't hold, a run of
them in one drive read.  A Write copies into the buffer and reads a sector first only if it covers part of it and
the sector is within the file's old contents.  Flush writes the changed sectors, a run of them in one drive write.

Offsets and lengths are bytes, and offsets are from the cluster's start.  A sector index is the sector's place in the
cluster, from 0.  The offsets and the cluster's size are a [`size`], so that a cluster can be 64 KB (128 sectors of
512 bytes).  Where a size is 16 bits, as on the W65C816, such a cluster's size arrives at Init as 0, and every Read
and Write then returns false.

Init doesn't check its allocations.

The W65C816 runs its own assembly of every method ([`FatClusterCacheW65C816.asm`]), which reaches the fields at the
offsets in [`FatW65C816.inc`]; HCP65's TestFatW65C816Layout checks those offsets against the class.  TestFatCache
tests the cache alone, on a [`CMemoryDrive`].

### [`CFatClusterCache::msCluster`]

The cluster held: its number, its first sector, the buffer and the two sets of flags ([`SClusterCache`]).

### [`CFatClusterCache::muiClusterSize`]

How many bytes a cluster holds, which is the buffer's size.  Init sets it.

### [`CFatClusterCache::muiSectorSize`]

How many bytes a sector holds.  Init sets it.

### [`CFatClusterCache::muiSectorsPerCluster`]

How many sectors a cluster has: Init divides the cluster size by the sector size.  GetSectorsPerCluster returns it.

### [`CFatClusterCache::muiBytesForBits`]

How many bytes each set of flags is allocated: a bit for each of the cluster's sectors, rounded up to whole bytes.  Init
works it out, and Invalidate and Flush clear as many.

### [`CFatClusterCache::muiSectorSizeShift`]

The sector size as a power of two: muiSectorSize is 1 shifted left by it.  Init works it out, and the methods
shift by it to turn a byte offset into a sector index and back, as the HCP65's processors divide in software.

### [`CFatClusterCache::mpcDrive`]

The drive the sectors are read from and written to.  Init sets it; the cache doesn't own it.

### [`CFatClusterCache::mbOwnCache`]

Whether Init allocated the buffer, so Kill frees it.  It is false when Init was given a buffer.

### [`CFatClusterCache::Init`]

Initialises the cache for pcDrive, holding no cluster.  It sets the sizes, allocates the two sets of flags and, if
puiCache is NULL, the buffer (`#!text malloc`), fills the buffer with zeros and clears the flags.

- `uiClusterSize`: bytes a cluster; it must be a whole number of sectors.
- `uiSectorSize`: bytes a sector, a power of two.
- `puiCache`: the buffer to use, uiClusterSize bytes that the caller keeps until Kill, or NULL to allocate one.
  HCP65's kernal gives each open file a buffer from its main memory heap this way.
- Returns: false if there was no memory for the buffer or the flags, with none kept: the cache can be killed, or
  initialised again, but not used.

### [`CFatClusterCache::Kill`]

Frees the two sets of flags, and the buffer if Init allocated it; a buffer it was given is only forgotten.  It
doesn't write changed sectors to the drive: call Flush first.  It must not be called on a cache that was never
initialised, as the pointers it frees are then whatever the memory held.

### [`CFatClusterCache::Read`]

Copies bytes of cluster uiCluster to puiDestination, from uiOffset on.  If the buffer holds another cluster it is
flushed and emptied first.  The length is cut to what the cluster has, up to uiMaximumOffset; the sectors that
covers and the buffer doesn't hold are read from the drive, each run of them in one read; then the bytes are
copied out of the buffer.

With no bytes to copy, because *puiLength is 0 or uiOffset is at uiMaximumOffset, it copies nothing and returns true.
The exception is a uiOffset at uiMaximumOffset on the start of a sector after the first, for which it returns false.

- `uiCluster`: the cluster's number, which says whether the buffer already holds it.
- `uiClusterFirstSector`: the drive's number for the cluster's first sector.
- `uiOffset`: where in the cluster to start, in bytes.
- `puiLength`: how many bytes are wanted; on return, how many of them are still wanted after this cluster's.
- `uiMaximumOffset`: where the file's contents end in this cluster: the cluster size, or less in the file's last
  cluster.
- Returns: false if uiOffset is past uiMaximumOffset or the cluster's end, if uiMaximumOffset is past the cluster's
  end, if uiOffset is at uiMaximumOffset on the start of a sector after the first, if the cluster held before couldn't
  be written to the drive (the cache then still holds it, changed), or if the drive couldn't read a sector (*puiLength
  is then unchanged).

### [`CFatClusterCache::Write`]

Copies bytes from puiSource into cluster uiCluster's buffer, from uiOffset on, and marks the sectors they touch as
held and changed.  Nothing goes to the drive until the cluster is flushed.  If the buffer holds another cluster it
is flushed and emptied first.  The write is cut at the cluster's end.

A sector the write covers only part of must keep its other bytes.  So the first sector and the last are read from
the drive before the copy, each only if the write covers part of it, the buffer doesn't hold it, and it is within
the file's old contents (up to the sector of the byte before uiPreviousMaximumOffset).  With
uiPreviousMaximumOffset 0, sector 0 still counts as old contents and is read.

With *puiLength 0 it copies nothing and returns true.

- `uiCluster`: the cluster's number.
- `uiClusterFirstSector`: the drive's number for the cluster's first sector.
- `uiOffset`: where in the cluster to start, in bytes.
- `puiLength`: how many bytes there are to write; on return, how many are left for the next cluster.
- `uiPreviousMaximumOffset`: where the file's contents ended in this cluster before the write.
- Returns: false if uiOffset is past uiPreviousMaximumOffset (the write would leave a gap) or the cluster's end, if
  uiPreviousMaximumOffset is past the cluster's end, if the cluster held before couldn't be written to the drive,
  or if a sector couldn't be read (*puiLength has been changed by then).

### [`CFatClusterCache::Flush`]

Writes the changed sectors of the cluster held to the drive, each run of them in one write, and clears the changed
flags.  Flush() does it for the cache's cluster; Flush(psCluster) is the same for the cluster it is given, which is
always the cache's.  With no cluster held, or nothing changed, it writes nothing.

- Returns: false if the drive couldn't write a run; the sectors then stay marked as changed.

### [`CFatClusterCache::Clear`]

Empties the cache without writing anything: it holds no cluster afterwards, and the changes it held are dropped.
[`CFatFile::Truncate`] and [`CFatFile::TruncateAfterPosition`] call it.

### [`CFatClusterCache::GetCache`]

Returns the buffer.  TestFatCache looks at its bytes.

### [`CFatClusterCache::IsSectorDirty`]

Whether sector uiSectorIndex of the cluster was changed and not written to the drive.  It is false for an index
past the cluster's end.

### [`CFatClusterCache::IsSectorCached`]

Whether the buffer holds sector uiSectorIndex of the cluster.  It is false for an index past the cluster's end.

### [`CFatClusterCache::GetSectorsPerCluster`]

Returns how many sectors a cluster has.

### [`CFatClusterCache::Invalidate`]

Empties psCluster: sets its cluster to [`NO_CLUSTER_CACHED`], fills the bytes of each sector the buffer held with
zeros, and clears both sets of flags.  It writes nothing to the drive.  Only the sectors held are cleared, as the
others are zeros already.

### [`CFatClusterCache::FlushAndInvalidate`]

Writes psCluster's changed sectors to the drive (Flush) and empties it (Invalidate).  When the write failed it leaves
the cluster as it was, still changed, so the next Flush tries again.  Read and Write call it when they are given another
cluster.

- Returns: false if a sector couldn't be written.

### [`CFatClusterCache::IsCached`]

Whether the buffer holds sector uiSectorIndex.  Unlike IsSectorCached it doesn't check the index is inside the
cluster.  Write asks it before reading a sector.

### [`CFatClusterCache::LastSectorBefore`]

Returns the index of the sector that holds the byte before offset uiEnd, and 0 when uiEnd is 0.  Read and Write
use it for the last sector that has any of the file's contents.

### [`CFatClusterCache::SelectCluster`]

Makes the cache the cluster's, for Read and Write: if it held another cluster, that one is written out first
(FlushAndInvalidate).

- `uiOffset`: where in the cluster the read or write starts.
- `uiMaximumOffset`: how far the file's contents go in the cluster.
- Returns: false if uiOffset isn't inside the cluster or is past uiMaximumOffset, if uiMaximumOffset is past the
  cluster's end, or if the other cluster couldn't be written.

### [`CFatClusterCache::CacheSector`]

Reads sector uiSectorIndex of psCluster from the drive into its place in the buffer, and marks it held and not
changed.  Write calls it for a sector it will change only part of.

- Returns: false if the drive couldn't read the sector; its flags are then unchanged.

### [`CFatClusterCache::WriteSector`]

Copies uiLength bytes from puiSource into the buffer at uiOffset, an offset in the cluster, and marks sector
uiSectorIndex held and changed.  The bytes must all be in that sector.  Write calls it for each sector it changes.
On the W65C816 the assembly's Write does it itself, and this isn't built.

### [`CFatClusterCache::SetCachedSector`]

Sets or clears the flag that says the buffer holds sector uiSectorIndex.

- Returns: false, changing nothing, if the index isn't below muiSectorsPerCluster.  No caller looks.

### [`CFatClusterCache::SetDirtySector`]

Sets or clears the flag that says sector uiSectorIndex was changed.

- Returns: false, changing nothing, if the index isn't below muiSectorsPerCluster.  No caller looks.
