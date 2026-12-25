## [`CIndexedMap`]

Records kept by OIndex, with every descriptor in a map in memory.  It is [`CIndexedData`] without the descriptor
tree: the records' bytes are in the same data files with the same data cache ([`CIndexedFilesEvicting`]), but the
descriptors (each record's size, slot and place in the cache) are all held in a [`CMapLongTemplate`] and written
whole to one file at Flush.  Only a test uses it (TestIndexedFilesCache.cpp, to try the data files and their cache
alone); the Codabase uses CIndexedData.

Its files:

- The data files go in the subdirectory Init is given, under the names it is given.
- The descriptors go in `Descriptors.IDX` (and `_Descriptors.IDX` in the backup directory) in the controller's
  directory itself, whatever the subdirectory, so two maps on one controller would share it.  The file is a map of
  each index to its [`SIndexedFileDataDescriptor`], the record's size and slot, and has the same bytes on every build.

Init begins and ends the controller's bracket itself, so it must be called with none open: inside one, its Begin fails
and its End ends the caller's bracket.  Files it can't read make it fail, and it leaves them as they were.  Flush needs
a bracket open, as every read and write of a record does.  Kill writes nothing: Flush first.  Nothing ever evicts a
descriptor, so EvictData does nothing.

### [`CIndexedMap::mcDescriptors`]

Every record's descriptor, by OIndex.  InitIndices reads it from the descriptors file; GetDescriptor, SetDescriptor,
UpdateDescriptorCache and RemoveDescriptor read and change it, and Flush writes it.

### [`CIndexedMap::mbDescriptorsWritten`]

Whether the descriptors file holds what the map holds.  InitIndices sets it true; SetDescriptor sets it false when it
adds a descriptor or changes a size or slot, and RemoveDescriptor whenever it is called; Flush writes the map when it
is false and sets it true if that succeeds.  CanKill reads it.

### [`CIndexedMap::mcDescriptorsFile`]

The durable file the descriptors are written to, `Descriptors.IDX`.  InitIndices names it, ReadDescriptors reads it
and WriteDescriptors writes it.

### [`CIndexedMap::Init`]

Initialises the map: keeps the user's eviction callback, then, inside a bracket it begins
and ends, reads the descriptors (InitIndices) and initialises the data files with a data cache of iDataCacheSize
bytes, giving them szDataExtension, szDescriptorName and szDescriptorRewrite ([`CIndexedFilesEvicting::Init`]).  The
shorter overload gives no callback, and takes its subdirectory as a `char*`.

- `pcEvictionUserCallback`: told when a record leaves the data cache, or NULL.
- Returns: false if the descriptors or the data files' list couldn't be read, or the bracket didn't end.  The bracket
  is then aborted, and the map can only be killed.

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
descriptors file if it has changed (WriteDescriptors).  If that write fails the map stays marked as unwritten, for the
next Flush.

- `bClearCache`: true also to take every record out of the data cache, if no record's write failed.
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

Starts the map empty and marked written, names the descriptors file and, if it exists, reads the map from it
(ReadDescriptors).

- Returns: false if the file couldn't be initialised ([`CDurableFile::Init`]), or exists and couldn't be opened or read.

### [`CIndexedMap::ReadDescriptors`]

Reads the descriptors file into a map of [`SIndexedFileDataDescriptor`]s and puts a descriptor made from each into
mcDescriptors, none of them in the cache.

- Returns: false, logging an error and adding nothing, if the file couldn't be read: it is cut short, or its descriptors
  aren't of [`SIndexedFileDataDescriptor`]'s size.  False, logged, if there is no memory for all of them: the map isn't
  used then (Init), as writing it would drop the records it hasn't.

### [`CIndexedMap::WriteDescriptors`]

Writes the descriptors file from its start: a map of what each descriptor keeps on disk
([`CIndexedDataDescriptor::GetFileDescriptor`]), made in memory first.  A file that was longer keeps its old end, which
ReadDescriptors doesn't reach.

- Returns: false if it couldn't be written.  It is false too, with the file as it was, if there is no memory for the
  whole map.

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
