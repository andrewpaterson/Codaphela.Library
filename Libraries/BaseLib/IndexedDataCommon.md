## [`CIndexedDataCommon`]

What CIndexedData and CIndexedMap share: records kept by OIndex in data files.  It gives a store of records of any
size, each found by its [`OIndex`]: Add, Set, Put, Get, Size, Contains and Remove.  Each record has a descriptor
([`CIndexedDataDescriptor`]: its size, its slot in a data file, and where it is in the data cache); the class leaves
keeping the descriptors to the class derived from it, through GetDescriptor, SetDescriptor, UpdateDescriptorCache and
RemoveDescriptor, and keeps the records' bytes in [`CIndexedFilesEvicting`].

- [`CIndexedData`] keeps the descriptors in a tree on disk with a cache in memory ([`CIndexedDescriptorsFile`]).  It
  is the one the Codabase uses, through [`CNamedIndexedData`].
- [`CIndexedMap`] keeps every descriptor in a map in memory, written whole at Flush.  Only a test uses it.

Each function looks up the descriptor, then hands it to the data files: Get reads through the cache, and Add, Set and
Put write through it ([`CIndexedFilesEvicting::SetData`] says when the bytes reach the file).  Index 0
([`NULL_O_INDEX`]) and -1 ([`INVALID_O_INDEX`]) aren't valid ([`IsValidIndex`]): every function but Contains logs an
error and fails for them.

A record of one size can be Set to another: it moves to a slot in the file for its new size.  Two counts differ: the
number of records (NumElements, NumIndices) and the number of slots in the data files (NumDatas), which counts every
slot ever written, emptied ones included.

### [`CIndexedDataCommon::mcData`]

The records' bytes: the data files and the data cache.  The derived class's Init initialises it, with itself as the
callback that keeps the descriptors; every read and write goes through it.

### [`CIndexedDataCommon::meWriteThrough`]

Whether a change is written to the files at once ([`IWT_Yes`]) or waits in the cache ([`IWT_No`]).  The derived
class's Init sets it, the same mode it gives mcData; IsWriteThrough and [`CIndexedData::Flush`] read it.

### [`CIndexedDataCommon::mpcIndexedDataEvictionCallback`]

The user's callback, told when a record leaves the data cache, or NULL.  Init sets it;
[`CIndexedData::DescriptorEvicted`] and [`CIndexedMap::DescriptorEvicted`] call its IndexEvicted.  The Codabase gives
none.

### [`CIndexedDataCommon::Init`]

Sets the user's eviction callback, and nothing else: the derived class's Init sets up the rest.

### [`CIndexedDataCommon::Kill`]

Kills the store.  [`CIndexedData::Kill`] and [`CIndexedMap::Kill`] say what each frees.

### [`CIndexedDataCommon::IsCaching`]

Whether there is a data cache.

### [`CIndexedDataCommon::IsWriteThrough`]

Whether the mode is [`IWT_Yes`].

### [`CIndexedDataCommon::IsFlushed`]

Whether no record in the data cache is waiting to be written.  It doesn't look at the descriptors:
[`CIndexedData::IsFlushed`], which hides it, checks those too.  Nothing calls it.

### [`CIndexedDataCommon::Add`]

Adds a record of uiDataSize bytes at oi.  It looks for oi without letting the descriptor tree evict anything.

- Returns: false, logging an error, if oi isn't valid or already holds a record, or uiDataSize is 0.  Otherwise what
  [`CIndexedFilesEvicting::SetData`] returns, which is true if any of its steps succeeded.

### [`CIndexedDataCommon::Set`]

Replaces the bytes of the record at oi.  `Set(oi, pvData)` writes as many bytes as the record holds now;
`Set(oi, pvData, uiDataSize)` writes uiDataSize bytes, moving the record to a slot of the new size if it differs.

- Returns: false, logging an error, if oi isn't valid or holds no record, or uiDataSize is 0.  Otherwise as Add's.

### [`CIndexedDataCommon::Put`]

Sets the record at oi to uiDataSize bytes, adding it if there is none.  [`CIndexedDataAccess::Put`] calls it.

- Returns: false, logging an error, if oi isn't valid or uiDataSize is 0.  Otherwise as Add's.

### [`CIndexedDataCommon::Get`]

Copies the record at oi into pvData.  `Get(oi, puiDataSize, pvData, uiMaxSize)` also sets puiDataSize to the record's
size (0 if there is none), and with pvData NULL gives only the size.

- `uiMaxSize`: the most bytes copied, 0 for all.  A record that isn't in the data cache and can't be (there is no
  cache, or it is larger than the whole cache) is copied whole whatever this says
  ([`CIndexedFilesEvicting::GetData`]).
- Returns: false if oi isn't valid (logging an error), holds no record, or can't be read.

### [`CIndexedDataCommon::Size`]

Returns the size of the record at oi in bytes, or 0 if there is none (logging an error if oi isn't valid).

### [`CIndexedDataCommon::Contains`]

Whether oi holds a record.

### [`CIndexedDataCommon::NumElements`]

How many records there are: NumIndices.

### [`CIndexedDataCommon::NumIndices`]

How many records there are: [`CIndexedData::NumIndices`] counts the descriptor tree's, [`CIndexedMap::NumIndices`]
the map's.

### [`CIndexedDataCommon::NumIndicesCached`]

How many descriptors are in memory: [`CIndexedData::NumIndicesCached`] counts those of the tree's in memory, and
[`CIndexedMap::NumIndicesCached`] all of them.

### [`CIndexedDataCommon::NumDatas`]

How many slots the data files hold, emptied ones included: in all of them, or in those for records of uiDataSize
bytes.  It isn't the number of records.

### [`CIndexedDataCommon::NumDataCached`]

How many records the data cache holds: all of them, or those of iSize bytes.

### [`CIndexedDataCommon::NumFiles`]

How many data files there are.

### [`CIndexedDataCommon::Remove`]

Removes the record at oi: takes away its descriptor (RemoveDescriptor).  If the record is cached, it also drops it
from the cache and empties its slot ([`CIndexedFilesEvicting::InvalidateData`]); a record that isn't cached keeps its
bytes in its slot.  The slot is never used again either way.

- Returns: false if oi isn't valid (logging an error) or holds no record.  It doesn't check RemoveDescriptor.

### [`CIndexedDataCommon::IsDirty`]

Whether the record at oi is in the data cache with changes not yet written to its file.  [`CIndexedData::IsDirty`]
answers false when oi's descriptor isn't in memory.

### [`CIndexedDataCommon::EvictData`]

Takes the record at oi out of the data cache, given its descriptor, writing it first if it is dirty.
[`CIndexedData::EvictData`] does it ([`CIndexedFilesEvicting::Evict`]); [`CIndexedMap::EvictData`] does nothing.

### [`CIndexedDataCommon::TestGetCachedObjectSize`]

Returns how many bytes oi takes in the data cache, its block's header included, or 0 if it isn't cached.  The tests
use it.

### [`CIndexedDataCommon::GetDescriptor`]

Copies the descriptor of oi into pcDescriptor.  The derived class keeps the descriptors.

- `bNoEviction`: true to find it without letting the descriptor tree evict anything.
- Returns: false if oi has no descriptor.

### [`CIndexedDataCommon::SetDescriptor`]

Sets the descriptor of oi, adding it if there is none.

- `bNoEviction`: as GetDescriptor's.
- Returns: false if it couldn't be set.

### [`CIndexedDataCommon::UpdateDescriptorCache`]

Sets where oi's descriptor says the record is cached, and its size there; NULL and 0 say it isn't.

- Returns: false if oi's descriptor isn't in memory.

### [`CIndexedDataCommon::RemoveDescriptor`]

Takes away the descriptor of oi.

- Returns: false if it couldn't.

### [`CIndexedDataCommon::Flush`]

Writes what the caches hold that isn't on disk yet.  [`CIndexedData::Flush`] and [`CIndexedMap::Flush`] say how.

- `bClearCache`: true also to empty the data cache.

### [`CIndexedDataCommon::GetData`]

Sets puiDataSize to the size pcDescriptor gives, then, if pvData isn't NULL, copies the record into it
([`CIndexedFilesEvicting::GetData`]).  The second Get and [`CIndexedData::StartIteration`] and
[`CIndexedData::Iterate`] call it.

- Returns: false if the record can't be read; true with pvData NULL.
