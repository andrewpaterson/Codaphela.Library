## [`CIndexedData`]

Records of any size kept by OIndex, in files on disk with caches in memory.  It is the Codabase's store of records:
[`CNamedIndexedData`] holds one, puts a name header in front of each record, and calls it from [`CCodabase`] under
the store's mutex (nothing here is thread safe).  The record functions themselves (Add, Set, Put, Get, Remove) are
[`CIndexedDataCommon`]'s; this class keeps the records' descriptors and ties the two halves together.

Its two halves are both in the config's subdirectory (`Index` in a Codabase) of the durable file controller's
directories:

- The descriptors: a tree from each [`OIndex`] to its record's size and slot ([`CIndexedDescriptorsFile`] over a
  [`CIndexTreeEvicting`]), its nodes in `.IDAT` files listed in `Index.IDX`, with as many in memory as the index cache
  size allows.
- The records' bytes: files of fixed-size slots, one or more for each record size (`<size>_<number>.DAT`, listed in
  `Files.IDX`), with a data cache in front ([`CIndexedFilesEvicting`]).

The two caches evict on their own, and each eviction keeps the other right.  A descriptor says where its record is in
the data cache, and only the copy in memory does; so when the tree evicts a descriptor,
[`CIndexedDescriptorsFile::IndexTreeNodeEvicted`] calls EvictData, which writes the record if it is dirty and takes it
out of the data cache.  When the data cache evicts a record, [`CIndexedFilesEvicting::CacheDataEvicted`] writes it and
clears its descriptor's cache part.

Changes wait in both caches until they are evicted or flushed.  Everything that reads or writes needs the controller's
bracket open, Init included; a Codabase keeps one open for as long as it is started ([`CCodabase::Start`]).  Kill
writes nothing: Flush, then end the bracket, then Kill.  CanKill says whether nothing is left unwritten.

### [`CIndexedData::mcIndices`]

The tree of descriptors.  Init initialises it with this object as its owner; GetDescriptor, SetDescriptor,
UpdateDescriptorCache and RemoveDescriptor go through it, as do the counts, the iteration and the checks.

### [`CIndexedData::mpcDurableFileControl`]

The durable file controller whose directories and bracket the files use.  Init sets it and Kill clears it; IsDurable
reads it.

### [`CIndexedData::mcConfig`]

Who frees the config: Init takes it from the [`CLifeInit`] it is given, and Kill kills and frees the config if the
CLifeInit said to ([`CValueIndexedDataConfig::Create`]'s does).

### [`CIndexedData::mpcConfig`]

The config ([`CIndexedDataConfig`]).  Init sets it and reads every setting from it; afterwards only the
ValidateConfig functions look at it.

### [`CIndexedData::Init`]

Initialises the store from cConfig: takes charge of the config, keeps the controller and the
user's data eviction callback, initialises the descriptor tree, and initialises the data files (`DAT`, `Files.IDX`,
`_Files.IDX`) and reads their list.  The controller's bracket must be open.

- Returns: false, logged, if the tree or the list couldn't be read.  Both are initialised all the same, so Kill it.

### [`CIndexedData::Kill`]

Kills the data files, the descriptor tree and the config, and clears the controller.  It writes nothing.  The two
halves can each refuse, logging an error:

- If the data cache holds a dirty record, [`CIndexedFilesEvicting::Kill`] frees nothing of the data half.
- If the tree has a changed node, [`CIndexTreeFile::Kill`] frees nothing of the tree.
- If the controller's bracket is open, the tree isn't freed, and of the data half only the cache is.

### [`CIndexedData::CanKill`]

Whether neither the data cache nor the descriptor tree has anything waiting to be written.

### [`CIndexedData::Flush`]

Writes what the caches hold that isn't on disk: every dirty record ([`CIndexedFilesEvicting::Flush`]) and then the
tree's changed nodes.  `Flush()` is `Flush(false)`.

- `bClearDataCache`: true also to take every record out of the data cache, if no record's write failed.
- Returns: false if a write failed.

### [`CIndexedData::IsDurable`]

Whether the controller keeps backup copies of the files ([`CDurableFileController::IsDurable`]).  Nothing calls it.

### [`CIndexedData::NumUnread`]

Returns how many times a node of the descriptor tree couldn't be read ([`CIndexTreeFile::NumUnread`]).

### [`CIndexedData::IsFlushed`]

Whether neither the descriptor tree nor the data cache has anything waiting to be written.  It hides
[`CIndexedDataCommon::IsFlushed`], which checks only the data cache.

### [`CIndexedData::NumIndices`]

How many records there are: the descriptors in the tree, in memory and on disk.  It counts them by walking the whole
tree ([`CIndexTreeEvicting::NumElements`]), which loads the nodes that aren't in memory and may evict others to make
room.

### [`CIndexedData::NumIndicesCached`]

How many descriptors are in memory ([`CIndexedDescriptorsFile::NumIndicesCached`]).

### [`CIndexedData::IsDirty`]

Whether the record at oi is in the data cache with changes not yet written.  It looks only at a descriptor already in
memory; one that isn't can't have its record cached, as evicting a descriptor evicts its record.

### [`CIndexedData::EvictKey`]

Evicts oi's descriptor from the tree's memory ([`CIndexedDescriptorsFile::Evict`]), and with it the record from the
data cache.  [`CIndexedDataAccess::Evict`] calls it.

- Returns: false if oi's descriptor isn't in memory, or the eviction failed.

### [`CIndexedData::EvictData`]

Takes the record at oi out of the data cache, writing it first if it is dirty ([`CIndexedFilesEvicting::Evict`]).
[`CIndexedDescriptorsFile::IndexTreeNodeEvicted`] calls it when the tree evicts the record's descriptor.

- Returns: false if the write or the eviction callback failed; true if the record wasn't cached.

### [`CIndexedData::FlushKey`]

Writes oi's record to its file if it is in the data cache with changes ([`CIndexedFilesEvicting::FlushData`]), then its
descriptor if that changed ([`CIndexedDescriptorsFile::Flush`]).  The record stays cached.  For an oi that was removed
it writes the removal.  [`CIndexedDataAccess::Flush`] calls it.

- Returns: false if a write failed or oi's descriptor isn't in memory, as when it was evicted: evicting it wrote it.

### [`CIndexedData::GetIndiciesSystemMemorySize`]

Returns how many bytes the descriptor tree has allocated in memory.

### [`CIndexedData::GetDataSystemMemorySize`]

Returns how many bytes the records in the data cache take, their headers included.  It isn't the size of the cache.

### [`CIndexedData::GetRootFlags`]

Returns the flags of the descriptor tree's root node.

### [`CIndexedData::DumpIndex`]

Prints the descriptor tree.

### [`CIndexedData::ValidateIndex`]

Checks the descriptor tree's structure.

- Returns: false if it is broken.

### [`CIndexedData::ValidateCache`]

Checks the data cache's structure.

- Returns: false if it is broken.

### [`CIndexedData::ValidateConfigInitialised`]

Checks that Init took a config: the life is initialised and holds one, and mpcConfig points at it.

- Returns: false, logging which check failed, if not.

### [`CIndexedData::ValidateConfigKilled`]

Checks that Kill let the config go: the life is killed and holds none, and mpcConfig is NULL.

- Returns: false, logging which check failed, if not.

### [`CIndexedData::TestGetDescriptor`]

Copies oi's descriptor into pcDescriptor without letting the tree evict anything.  The tests use it.

- Returns: false if oi has no record.

### [`CIndexedData::StartIteration`]

Starts walking the records, in the tree's order (ascending OIndex on a little-endian CPU): returns the first OIndex,
sets piDataSize to its record's size and copies the record into pvData unless it is NULL.
[`CNamedIndexedData::StartIndexIteration`] calls it.

- `iMaxDataSize`: the most bytes copied, 0 for all.
- Returns: the OIndex, or [`INVALID_O_INDEX`] if there are no records or, logged, if the record couldn't be read.  Only
  the log tells the two apart.

### [`CIndexedData::Iterate`]

Returns the next record in the walk psIterator holds, as StartIteration does.

- Returns: the OIndex, or [`INVALID_O_INDEX`] past the last record or, logged, if the record couldn't be read.

### [`CIndexedData::NextIndex`]

Returns the next index in the tree's order, without reading its record.

- `psIterator`: where the walk is.  Init it ([`SIndexTreeFileIterator::Init`]) before the first call, and Kill it if the
  walk is stopped before its end.
- Returns: [`INVALID_O_INDEX`] at the end.  The iterator's bPassedOver then says whether a node of the index couldn't be
  read.

### [`CIndexedData::GetIterated`]

Copies out the data of the record a walk has come to, for StartIteration and Iterate.

- `oi`: the index the walk came to, or [`INVALID_O_INDEX`] when it has ended.
- `pcDescriptor`: the record's descriptor, which says where the data is.
- Returns: oi; [`INVALID_O_INDEX`] when the walk has ended or, with an error logged, when the data can't be read.

### [`CIndexedData::GetDescriptor`]

Copies oi's descriptor from the tree into pcDescriptor, loading it from disk if it isn't in memory.

- `bNoEviction`: true to load it without letting the tree evict other descriptors to make room.
- Returns: false if oi has no record.

### [`CIndexedData::SetDescriptor`]

Puts pcDescriptor into the tree as oi's, adding it if there is none.

- `bNoEviction`: as GetDescriptor's.
- Returns: false if the tree couldn't put it.

### [`CIndexedData::UpdateDescriptorCache`]

Sets where oi's descriptor in memory says the record is cached ([`CIndexedDescriptorsFile::SetCache`]).

- Returns: false if the descriptor isn't in memory.

### [`CIndexedData::RemoveDescriptor`]

Removes oi's descriptor from the tree.

- Returns: false if the tree couldn't remove it.

### [`CIndexedData::DescriptorEvicted`]

Passes on news that a record left the data cache: if the user gave a data eviction callback, it calls the callback's
IndexEvicted; with none it does nothing.  [`CIndexedFilesEvicting`] calls it, once the record's descriptor has stopped
pointing at the cache.  The Codabase gives no callback; only tests do.

- Returns: false if the callback failed.
