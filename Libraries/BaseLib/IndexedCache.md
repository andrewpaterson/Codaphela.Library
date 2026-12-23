## [`SIndexedCacheDescriptor`]

The header before each record in the data cache: its OIndex and dirty flag.  It is the cache's own header
([`SMemoryCacheDescriptor`]: the links to the records allocated before and after, and the record's size) with two
fields added.  [`CIndexedCache::Init`] tells the memory cache to leave room for one before each record's bytes, and
[`CIndexedCache::GetDescriptor`] finds it from the bytes.

When the memory cache evicts a record it has only the bytes and this header to go by: the [`OIndex`] says whose
record it is, so [`CIndexedFilesEvicting::CacheDataEvicted`] can find the record's descriptor, and the flag says
whether the bytes must be written to the record's file first.

### [`SIndexedCacheDescriptor::iFlags`]

The record's flags, of which there is one: [`CACHE_DESCRIPTOR_FLAG_DIRTY`], set while the cached bytes differ from
the record's file.  [`CIndexedCache::Allocate`] sets it to 0 and [`CIndexedCache::SetDirty`] sets the flag;
[`CIndexedFilesEvicting::EvictWriteData`] and [`CIndexedFilesEvicting::WriteEvictedData1b`] clear it once they have
written the record, whether or not the write worked.

### [`SIndexedCacheDescriptor::oi`]

The [`OIndex`] of the record whose bytes follow.  [`CIndexedCache::Allocate`] sets it.

## [`CIndexedCache`]

The cache of records' bytes in memory, each with its OIndex and a dirty flag.  It is a [`CMemoryCache`] whose
elements each have an [`SIndexedCacheDescriptor`] in front, and most of its functions only pass the call on.
[`CIndexedFilesEvicting`] holds the only one (its data cache), in front of the indexed data files, and is the memory
cache's eviction callback.

How it is driven:

- [`CIndexedFilesEvicting::Init`] calls Init with the cache's size, or Zero when the size is 0 and nothing is
  cached.
- Allocate gives memory for a record's bytes, which the caller copies in.  The record's
  [`CIndexedDataDescriptor`] keeps the pointer; the cache itself can't find a record by [`OIndex`] (only
  TestGetDescriptor can, by walking).
- The memory cache is a ring: a new record goes after the newest, over the oldest ones, which are evicted in the
  order they were allocated, however lately they were read.  For each one the memory cache calls
  [`CIndexedFilesEvicting::CacheDataEvicted`], which writes it to its file if it is dirty and clears the pointer in
  its descriptor.
- With write-through off, [`CIndexedFilesEvicting::SetData`] calls SetDirty on a record it has changed, and the
  record is written when it is evicted or flushed.
- Invalidate takes one record out without writing it, when it is removed, replaced by one of another size, or
  evicted with its descriptor.
- [`CIndexedFilesEvicting::Flush`] walks the records with StartIteration and Iterate, writes the dirty ones, and may
  Clear the cache.  Kill frees it; [`CIndexedFilesEvicting::Kill`] refuses while a record is dirty.

A record's pointer is good until the record is evicted or invalidated.  The cache writes nothing itself and knows
nothing of the files.

### [`CIndexedCache::mcCache`]

The memory cache: one block holding the records, each after its header.  Every function but Zero goes through it.

### [`CIndexedCache::Init`]

Allocates the cache ([`CMemoryCache::Init`]) with headers the size of an [`SIndexedCacheDescriptor`].

- `iCacheSize`: the bytes for records, each of which takes its header's size as well as its own.
- `pcEvictionCallback`: called with each record the cache evicts to make room, before its bytes are overwritten.

### [`CIndexedCache::Zero`]

Fills the object with zeros, for a cache that is never used: [`CIndexedFilesEvicting::Init`] calls it instead of
Init when its cache size is 0.  A zeroed cache has no block.  Invalidate with NULL is safe on it, and ValidateCache
logs an error and returns false; the other functions read through a NULL pointer.
[`CIndexedFilesEvicting::GetSystemMemorySize`] calls GetAllocatedSize without asking whether it is caching, so it
does just that when the cache size is 0.  This is a bug.

### [`CIndexedCache::Kill`]

Frees the cache's block ([`CMemoryCache::Kill`]).  It doesn't call the eviction callback, so dirty records still in
it are lost.

### [`CIndexedCache::Allocate`]

Allocates memory for a record of uiDataSize bytes ([`CMemoryCache::Allocate`], which first evicts whatever older
records lie where it goes), and sets its header's OIndex to oi and its flags to 0.  The bytes aren't set: the caller
copies the record in.

It then checks that the memory it got is uiDataSize bytes.  The memory cache cuts the size to 32 bits, so in a 64 bit
build a record of 4GB or more gets too few; Allocate fails then, but the short element stays in the cache under oi's
name.

- Returns: the record's memory, or a failed result if the record and its header are larger than the whole cache
  ([`CIndexedCacheResult`]).

### [`CIndexedCache::Clear`]

Empties the cache without calling the eviction callback ([`CMemoryCache::Clear`]).
[`CIndexedFilesEvicting::Flush`] calls it after it has written every dirty record and cleared their descriptors'
pointers.

### [`CIndexedCache::Invalidate`]

Takes the record whose bytes are at pvCache out of the cache, without calling the eviction callback and without
writing it ([`CMemoryCache::Deallocate`]).  NULL is ignored.  Its room is used again only when allocation comes
round to it.

### [`CIndexedCache::SetDirty`]

Sets the dirty flag in the header of the record whose bytes are at pvCache, so that the record is written to its
file when it is evicted or flushed.

### [`CIndexedCache::GetCache`]

Returns the record's bytes from its header: the memory straight after it.  Nothing calls it.

### [`CIndexedCache::GetDescriptor`]

Returns the header of the record whose bytes are at pvData: the memory straight before them.  It doesn't check that
pvData is a record's.

### [`CIndexedCache::StartIteration`]

Returns the bytes of the oldest record, to start a walk that Iterate continues; NULL if the cache is empty.

### [`CIndexedCache::Iterate`]

Returns the bytes of the record allocated after the one at pvCurrent, or NULL after the newest.

### [`CIndexedCache::NumCached`]

How many records the cache holds, counted by walking them.  NumCached(iSize) counts those of exactly iSize bytes.

### [`CIndexedCache::GetIndexCacheDescritorSize`]

Returns the size of the header before each record, an [`SIndexedCacheDescriptor`]'s.  Nothing calls it.

### [`CIndexedCache::GetCacheSize`]

Returns how many bytes the cache has for records and their headers.  Nothing calls it.

### [`CIndexedCache::GetAllocatedSize`]

Returns how many bytes the records in the cache take, headers included, added up by walking them.

### [`CIndexedCache::CanCache`]

Whether a record of uiDataSize bytes could be cached at all: it and its header are no larger than the cache.
[`CIndexedFilesEvicting`] asks before it allocates, and reads or writes a larger record straight from its file.

### [`CIndexedCache::ValidateCache`]

Checks the cache's links and sizes ([`CMemoryCache::ValidateCache`]).

- Returns: false if a fault was found, which is also logged.

### [`CIndexedCache::TestGetDescriptor`]

Walks the cache for the first record whose header has oi, oldest first.  For tests
([`CIndexedFilesEvicting::TestGetCachedObjectSize`]).

- Returns: the record's bytes, not its header as the name says; NULL if no record has oi.

### [`CIndexedCache::Dump`]

Prints every record in the cache ([`CMemoryCache::Dump`]).  Nothing calls it.
