## [`CIndexedMap`]

Records kept by OIndex, with every descriptor in a map in memory.  It is [`CIndexedData`] without the descriptor
tree: the records' bytes are in the same data files with the same data cache ([`CIndexedFilesEvicting`]), but the
descriptors (each record's size, slot and place in the cache) are all held in a [`CMapLongTemplate`] and written
whole to one file at Flush.  Only a test uses it (TestIndexedFilesCache.cpp, to try the data files and their cache
alone); the Codabase uses CIndexedData.

Its files:

- The data files go in the subdirectory Init is given, under the names it is given.
- The descriptors go in `Descriptors.IDX` (and `_Descriptors.IDX` in the backup directory) in the controller's
  directory itself, whatever the subdirectory, so two maps on one controller would share it.  The descriptors are
  written as their raw bytes, cache pointers included; Init clears those when it reads them back.

Init begins and ends the controller's bracket itself, so it must be called with none open: inside one, its Begin fails
and its End ends the caller's bracket.  Flush needs a bracket open, as every read and write of a record does.  Kill
writes nothing: Flush first.  Nothing ever evicts a descriptor, so EvictData does nothing.

### [`CIndexedMap::mcDescriptors`]

Every record's descriptor, by OIndex.  InitIndices reads it from the descriptors file; GetDescriptor, SetDescriptor,
UpdateDescriptorCache and RemoveDescriptor read and change it, and Flush writes it.

### [`CIndexedMap::mbDescriptorsWritten`]

Whether the descriptors file holds what the map holds.  InitIndices sets it true; SetDescriptor sets it false when it
adds a descriptor or changes a size or slot, and RemoveDescriptor whenever it is called; Flush writes the map when it
is false and sets it true.  CanKill reads it.

### [`CIndexedMap::mcDescriptorsFile`]

The durable file the descriptors are written to, `Descriptors.IDX`.  InitIndices names it and reads it; Flush writes
it.

### [`CIndexedMap::Init`]

Initialises the map: keeps the user's eviction callback and the write-through mode, then, inside a bracket it begins
and ends, reads the descriptors (InitIndices) and initialises the data files with a data cache of iDataCacheSize
bytes.  The data files are named `DAT`, `Files.IDX` and `_Files.IDX`: szDataExtension, szDescriptorName and
szDescriptorRewrite are ignored.  The shorter overload gives no callback, and takes its subdirectory as a `char*`.

- `pcEvictionUserCallback`: told when a record leaves the data cache, or NULL.

### [`CIndexedMap::Kill`]

Kills the data files, the descriptors file and the map.  It writes nothing.

### [`CIndexedMap::CanKill`]

Whether no record in the data cache is dirty and the descriptors file holds what the map holds.

### [`CIndexedMap::DescriptorEvicted`]

Calls the user's eviction callback's IndexEvicted for a record that left the data cache, if there is a callback.  It
doesn't change the descriptor: [`CIndexedFilesEvicting`] has already cleared its cache part.

- Returns: what the callback returns, or true with none.

### [`CIndexedMap::Flush`]

Writes every dirty record to its file ([`CIndexedFilesEvicting::Flush`]), then writes the whole map to the
descriptors file if it has changed.  It marks the map written even if that write failed.

- `bClearCache`: true also to take every record out of the data cache.
- Returns: false if a write failed.

### [`CIndexedMap::NumIndices`]

How many records there are: the descriptors in the map.

### [`CIndexedMap::NumIndicesCached`]

How many descriptors are in memory: all of them, the same as NumIndices.

### [`CIndexedMap::IsDirty`]

Whether the record at oi is in the data cache with changes not yet written to its file.

### [`CIndexedMap::EvictData`]

Does nothing and returns true: the map never evicts a descriptor, so nothing needs a record taken out of the data
cache with it.

### [`CIndexedMap::TestGetDescriptor`]

Copies oi's descriptor into pcDescriptor.  The tests use it.

- Returns: false if oi has no record.

### [`CIndexedMap::InitIndices`]

Names the descriptors file and reads the map from it if it exists, clearing the cache pointers it read
(NullCachedDescriptors); otherwise starts the map empty.  It marks the map written.  It doesn't check the read.

- `bDirtyTesting`: unused.

### [`CIndexedMap::NullCachedDescriptors`]

Clears every descriptor's cache part: the pointers read from the file point into a cache that no longer exists.

### [`CIndexedMap::GetDescriptor`]

Copies oi's descriptor into pcDescriptor, which may be NULL to ask only whether there is one.

- `bNoEviction`: ignored; the map never evicts.
- Returns: false if oi has no descriptor.

### [`CIndexedMap::SetDescriptor`]

Adds pcDescriptor as oi's descriptor, or updates the one there ([`CIndexedDataDescriptor::Update`]), marking the map
unwritten if it added one or the size or slot changed.

- `bNoEviction`: ignored.
- Returns: false if adding failed; true for an update.

### [`CIndexedMap::UpdateDescriptorCache`]

Sets where oi's descriptor says the record is cached, and its size there; NULL and 0 say it isn't.

- Returns: false if oi has no descriptor.

### [`CIndexedMap::RemoveDescriptor`]

Removes oi's descriptor from the map and marks the map unwritten, whether or not there was one.

- Returns: false if oi had no descriptor.
