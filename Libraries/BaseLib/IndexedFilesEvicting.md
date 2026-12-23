## [`CIndexedFilesEvicting`]

A store's record files with a cache of records in memory in front of them.  It reads and writes the records'
bytes; it doesn't keep their descriptors.  A record's descriptor ([`CIndexedDataDescriptor`]) says where its bytes
are: a slot in a file ([`CIndexedFiles`]), a block of the cache ([`CIndexedCache`]), or both.  Its owner, a
[`CIndexedData`] (or, in a test, a [`CIndexedMap`]), keeps the descriptors and passes one in with each call; when
CIndexedFilesEvicting changes where a record is, it tells the owner through a [`CIndexedFilesEvictionCallback`].

How a write goes depends on the cache and the write-through mode:

- No cache (a cache size of 0), or a record too big for the whole cache: the bytes go straight to the file.
- [`IWT_Yes`]: the bytes go into the cache and to the file at once, so nothing is ever dirty.
- [`IWT_No`]: the bytes go into the cache only, marked dirty, and the descriptor keeps pointing at the old slot (or
  none).  They reach the file when the cache evicts them, when the descriptor tree evicts their descriptor
  ([`CIndexedData::EvictData`] calls Evict), or at Flush.

A record of a new size gets a new slot at the end of the file for that size, and its old slot is emptied
([`CIndexedFiles`] says why the files only grow).  Everything that touches a file needs the durable file controller's
bracket open.

A record that can't be written keeps its old slot and bytes, and SetData, Flush or Evict returns false.  The new bytes
stay in the cache, marked dirty, and the next Flush writes them again.  They are lost only if the cache needs their
block before that (CacheDataEvicted, which logs an error).

### [`CIndexedFilesEvicting::mcDataCache`]

The cache of records in memory, each block headed by the record's [`OIndex`] and a dirty flag
([`SIndexedCacheDescriptor`]).  Init makes it when given a size, or zeroes it; SetCacheData and GetData put records
in, and it calls CacheDataEvicted for each record it evicts to make room.

### [`CIndexedFilesEvicting::mcDataFiles`]

The record files, `<size>_<number>.DAT`, and their list, `Files.IDX`.  Init initialises and reads them; every read and
write of a record's slot goes through them.

### [`CIndexedFilesEvicting::mbCaching`]

Whether there is a cache: true if Init was given a cache size.  Most calls check it first.

### [`CIndexedFilesEvicting::meWriteThrough`]

Whether a change goes to the file at once ([`IWT_Yes`]) or waits in the cache ([`IWT_No`]).  Init sets it; SetData
and InvalidateData read it.

### [`CIndexedFilesEvicting::mpcEvictionCallback`]

The owner, told of every change to where a record is.  Init sets it.

### [`CIndexedFilesEvicting::Init`]

Initialises the record files in szSubDirectory under the names given and reads their list (needing the controller's
bracket open; a failure isn't reported), then makes a cache of iCacheSize bytes, or none if it is 0.
[`CIndexedData::Init`] gives the names `DAT`, `Files.IDX` and `_Files.IDX`.

### [`CIndexedFilesEvicting::Kill`]

Kills the cache and the record files.

- If the cache holds a dirty record it logs that Flush must come first and kills nothing.  The record files' Kill
  also fails, unreported, while the bracket is open.

### [`CIndexedFilesEvicting::GetData`]

Copies the record pcDescriptor describes into pvData.  From the cache if it is there; otherwise, if it fits the
cache, it reads the slot into a new cache block, copies it and tells the owner where it is cached
(UpdateDescriptorCache).  A record that can't be cached (no cache, or too big for it) is read straight from its file
into pvData: whole ([`CIndexedFiles::Read`]) if pvData has room for it, else only its first uiMaxDataSize bytes
([`CIndexedFiles::ReadPart`]).  [`CNamedIndexedData::GetWithName`] and the other Gets beside it first read into a
2 KB buffer and read again if the record was bigger, so they rely on this.

- `uiMaxDataSize`: the most bytes copied, 0 for all.
- Returns: false if the slot can't be read, or the cache can't give a block for a record that fits it.

### [`CIndexedFilesEvicting::SetData`]

Writes uiDataSize bytes as the record oi, whose present descriptor is pcDescriptor (NULL for a new record), then
gives the owner the new descriptor (SetDescriptor).  With a cache and a record that fits it, the bytes go into the
cache (SetCacheData): with [`IWT_Yes`] they are written to the file too, with [`IWT_No`] the block is marked dirty and
the descriptor keeps the old slot.  Otherwise the bytes go to the file (WriteThroughData) and any cached copy is
dropped.

If the file can't be written, the descriptor keeps the old slot.  With a cache the new bytes stay in it, marked dirty,
for Flush to write; without one the record is left as it was.

- Returns: false if the file can't be written, the owner can't set the descriptor or, with [`IWT_No`], the cache can't
  give a block, which leaves the record's old bytes in place.  With [`IWT_Yes`], a record that is written but that
  the cache can't give a block returns true.

### [`CIndexedFilesEvicting::Flush`]

Writes every dirty record in the cache to its file, telling the owner its new slot, and marks it clean.  It then
calls the owner's DescriptorEvicted for every record it handled, dirty or not and whether or not it clears the cache.

- `bClearCache`: true also to take every record out of the cache: their descriptors stop pointing at it, and the cache
  is emptied if no write failed.
- Returns: false if a write failed; true with no cache.

### [`CIndexedFilesEvicting::IsFlushed`]

Whether no record in the cache is dirty.  True with no cache.

### [`CIndexedFilesEvicting::IsCaching`]

Whether there is a cache.

### [`CIndexedFilesEvicting::IsWriteThrough`]

Whether the mode is [`IWT_Yes`].  Nothing calls it: [`CIndexedDataCommon::IsWriteThrough`] reads its own copy of
the mode.

### [`CIndexedFilesEvicting::NumCached`]

How many records the cache holds: all of them, or those of iSize bytes.  0 with no cache.

### [`CIndexedFilesEvicting::NumFiles`]

How many record files there are ([`CIndexedFiles::NumFiles`]).

### [`CIndexedFilesEvicting::NumDatas`]

How many slots the record files hold, emptied ones included: in all of them, or in those for records of iDataSize
bytes.

### [`CIndexedFilesEvicting::Evict`]

Takes the record oi out of the cache, if pcDescriptor says it is there: writes it to its file if it is dirty (telling
the owner its new slot), clears its descriptor's cache, gives its block back, then calls the owner's
DescriptorEvicted.  [`CIndexedData::EvictData`] calls it when the descriptor tree evicts the record's descriptor, the
only thing that knows where the record is cached.

- Returns: false if the descriptor says the cached record is 0 bytes, or a write or the owner fails; true if it
  wasn't cached.

### [`CIndexedFilesEvicting::InvalidateData`]

Drops the record pcDescriptor describes: gives its cache block back and empties its slot in the file
([`CIndexedFiles::Delete`]).  With a cache but the mode [`IWT_Unknown`] it logs an error and does neither.
[`CIndexedDataCommon::Remove`] calls it, but only for a record that is cached.

### [`CIndexedFilesEvicting::GetSystemMemorySize`]

Returns how many bytes the cache has allocated ([`CMemoryCache::GetAllocatedSize`]).

### [`CIndexedFilesEvicting::ValidateCache`]

Checks the cache's structure ([`CMemoryCache::ValidateCache`]).

- Returns: false if it is broken.

### [`CIndexedFilesEvicting::TestGetCachedObjectSize`]

Returns how many bytes oi takes in the cache, its block's header included, or 0 if it isn't cached.  It walks the
whole cache.  The tests use it.

### [`CIndexedFilesEvicting::SetCacheData`]

Puts uiDataSize bytes for oi into the cache.  A cached copy of the same size is overwritten in place; otherwise a new
block is taken (CacheAllocate, which may evict other records) and filled, and a cached copy of another size is given
back.  It marks nothing dirty: SetData does.

- Returns: the block, or NULL if the cache couldn't give one.  An old copy of another size is then kept in the cache,
  though the descriptor SetData sets no longer points at it.

### [`CIndexedFilesEvicting::CacheAllocate`]

Takes a block of uiDataSize bytes from the cache for oi, marked clean.  To make room [`CMemoryCache::Allocate`] may
evict other records, calling CacheDataEvicted for each.

- Returns: the block, or a failed result.

### [`CIndexedFilesEvicting::WriteThroughData`]

Writes the record's bytes to a slot: a new slot at the end of a file if pcDescriptor has none, its slot if the size is
unchanged, or a new slot (the old one emptied) if the size changed.

- `pcPosIndex`: set to where the record's bytes are, as a place in bytes ([`CFilePosIndex`]): the slot written or, if
  the write failed, the slot it had, which is one with no file for a record that had none.
- Returns: false if the write failed.  The old slot is emptied only once a new one is written.

### [`CIndexedFilesEvicting::WriteEvictedData1b`]

Writes a cached record to its file if its block is dirty: it gets the record's descriptor from the owner (by the
[`OIndex`] in the block's header) and writes it (WriteEvictedData2).  A clean record is only told to stop pointing at
the cache, if eClearCache asks for that.  Flush and CacheDataEvicted call it.

- `bNoEviction`: true to keep the owner's descriptor tree from evicting while it is asked; Flush passes true.

### [`CIndexedFilesEvicting::EvictWriteData`]

Does what WriteEvictedData1b does, for the record pcDescriptor describes: writes it if dirty; a clean one, with
[`CC_Yes`], is told to stop pointing at the cache and its block given back.  Evict calls it.

### [`CIndexedFilesEvicting::WriteEvictedData2`]

Writes the cached bytes pvData to the record's file, marks the block clean and gives the owner its new descriptor
(SetDescriptor).  Once they are written, with [`CC_Yes`] it gives the block back and clears the descriptor's cache;
with [`CC_YesDontInvalidate`] it only clears the descriptor's cache, the caller giving the block back.

- Returns: false if the descriptor says the cached record is 0 bytes, the write fails, or the owner fails.  If the
  write fails the record stays in the cache, dirty.

### [`CIndexedFilesEvicting::CompareDiskToMemory`]

Whether the record's slot holds the same bytes as pvData; false if it has no slot.  It doesn't check that the slot was
read.  Its comment also says it timestamps the descriptor, which it doesn't.  Nothing calls it.

### [`CIndexedFilesEvicting::ClearDescriptorCache`]

Tells the owner that the record psCached holds is no longer cached (UpdateDescriptorCache with NULL).  Nothing calls
it.

### [`CIndexedFilesEvicting::CacheDataEvicted`]

Writes a record the cache is evicting to its file if it is dirty, its descriptor no longer pointing at the cache, then
calls the owner's DescriptorEvicted.  [`CMemoryCache::Allocate`] calls it for each record it evicts to make room, and
ignores what it returns: a record whose write failed is evicted all the same.

- Returns: false if the write or the owner failed.
