## [`CIndexedDescriptorsFile`]

The tree from each record's OIndex to its descriptor: its size and where it is.  [`CIndexedData`] keeps one: the
key is the record's [`OIndex`], its eight bytes as they lie in memory, and the value its [`CIndexedDataDescriptor`].
The tree is a [`CIndexTreeEvicting`], so its nodes live in index files on disk (`.IDAT`, [`CIndexedFiles`]) and only
as many as its cache size allows are in memory; it evicts the others as its eviction strategy chooses.

Only part of a descriptor reaches the disk: the record's size and its slot in a data file.  Where the record is in the
data cache is kept in the descriptor in memory alone (IndexTreeDataSize, IndexTreeWriteData and IndexTreeReadData,
which the tree calls, see to that).  Every build writes the same nodes: the part written is a
[`SIndexedFileDataDescriptor`], and the descriptor's size in memory, which depends on the build, is written as 40, the
64 bit PC's.  So when the tree evicts a descriptor, the record must leave the data cache with it, or nothing would know
where it is cached: IndexTreeNodeEvicted calls [`CIndexedData::EvictData`], which writes it to its file if it is dirty
and gives its block back.

The tree walks a key from its last byte ([`IKR_Yes`]), so on a little-endian CPU StartIteration and Iterate give the
records in ascending order of OIndex.

### [`CIndexedDescriptorsFile::mcIndexTree`]

The tree of descriptors, keyed by OIndex.  Init initialises it with this object as the callback that sizes, writes and
reads its values, and as (or behind) the callback told when it evicts a node; every other function goes through it.

### [`CIndexedDescriptorsFile::mpcIndexedData`]

The CIndexedData whose descriptors these are.  Init sets it; IndexTreeNodeEvicted calls its EvictData, and NumDatas
asks it.

### [`CIndexedDescriptorsFile::mcEvictionCallbackWrapper`]

When the user gave a callback for evicted descriptors, the callback the tree calls: the user's first, then this
object's IndexTreeNodeEvicted ([`CIndexTreeEvictionCallbackWrapper`]).  Init sets it; unused when there is no user
callback.

### [`CIndexedDescriptorsFile::Init`]

Initialises the tree in szSubDirectory of the durable file controller's directories, with uiIndexCacheSize bytes of
memory, the eviction strategy given, keys walked from their last byte, and pcIndexedData as
the owner told of evictions.  The longer overload also takes the user's eviction callback (put in front of this
object's through the wrapper) and the tree's data orderer; [`CIndexedData::Init`] calls it with its config's.  Nothing
calls the shorter one.

- `pcEvictionCallback`: the user's callback, or NULL for none.
- Returns: false, logged, if the tree couldn't be read ([`CIndexTreeFile::Init`]).  Kill it all the same.

### [`CIndexedDescriptorsFile::Kill`]

Kills the tree ([`CIndexTreeFile::Kill`]).  The tree logs an error and frees nothing if the controller's bracket is
open or it has a changed node that isn't written.

### [`CIndexedDescriptorsFile::Remove`]

Removes oi's descriptor from the tree.

- Returns: false if the tree couldn't remove it.

### [`CIndexedDescriptorsFile::Get`]

Copies oi's descriptor into pcDescriptor, loading its node from disk if it isn't in memory.  Its cache part is NULL
unless the node was already in memory with the record cached.

- `bNoEviction`: true to load it without letting the tree evict other nodes to make room
  ([`CIndexTreeEvicting::GetWithoutEviction`]); the overload without it lets the tree evict.
- Returns: false if oi has no descriptor.

### [`CIndexedDescriptorsFile::Set`]

Puts pcDescriptor into the tree as oi's descriptor, adding it if there is none.

- `bNoEviction`: as Get's ([`CIndexTreeEvicting::PutWithoutEviction`]).
- Returns: false if the tree couldn't put it.

### [`CIndexedDescriptorsFile::SetCache`]

Sets where oi's descriptor says the record is in the data cache, and its size there, in the node in memory; NULL and 0
say it isn't cached.  It doesn't load the node or mark it changed: the cache part isn't written to disk.

- Returns: false if oi's node isn't in memory.

### [`CIndexedDescriptorsFile::Flush`]

`Flush()` writes the tree's changed nodes to disk ([`CIndexTreeEvicting::Flush`]).
`Flush(oi)` writes oi's node, and the nodes above it that change with it, if the node is changed
([`CIndexTreeFile::Flush`]).  [`CIndexedData::FlushKey`] calls it.

- Returns: false if a write failed or, for one descriptor, its node isn't in memory.

### [`CIndexedDescriptorsFile::NumElements`]

How many descriptors the tree holds: NumIndices.  Nothing calls it.

### [`CIndexedDescriptorsFile::NumIndices`]

How many descriptors the tree holds, in memory and on disk.  It counts them by walking the whole tree
([`CIndexTreeEvicting::NumElements`]), which loads the nodes that aren't in memory and may evict others to make room.

### [`CIndexedDescriptorsFile::NumIndicesCached`]

How many descriptors are in memory.  The nodes in memory that hold no descriptor (the tree's inner nodes) aren't
counted.

### [`CIndexedDescriptorsFile::NumDatas`]

How many slots the owner's data files hold ([`CIndexedDataCommon::NumDatas`]), not a count of descriptors.  Nothing
calls it.

### [`CIndexedDescriptorsFile::NumUnread`]

Returns how many times a node of the tree couldn't be read ([`CIndexTreeFile::NumUnread`]).

### [`CIndexedDescriptorsFile::IsFlushed`]

Whether the tree has no changed node waiting to be written.

### [`CIndexedDescriptorsFile::Evict`]

Evicts oi's node from the tree's memory ([`CIndexTreeEvicting::Evict`]), which calls IndexTreeNodeEvicted, so the
record leaves the data cache too.

- Returns: false if oi's node isn't in memory, or the eviction failed.

### [`CIndexedDescriptorsFile::StartIteration`]

Starts walking the tree: returns the first OIndex and copies its descriptor into pvData, at most iMaxDataSize bytes,
and its size into piDataSize.  [`CIndexedData::StartIteration`] calls it.

- Returns: the OIndex, or [`INVALID_O_INDEX`] if the tree is empty.

### [`CIndexedDescriptorsFile::Iterate`]

Returns the next OIndex in the walk psIterator holds, and copies its descriptor as StartIteration does.

- Returns: the OIndex, or [`INVALID_O_INDEX`] past the last.

### [`CIndexedDescriptorsFile::IndexTreeNodeEvicted`]

Takes the record of the descriptor the tree is evicting out of the data cache: calls the owner's EvictData with its
OIndex and descriptor.  The tree calls it, through the wrapper when there is a user callback.  A Debug build first
checks the key and the value are an OIndex and a descriptor in size.

- Returns: false if the record couldn't be written or the owner failed.

### [`CIndexedDescriptorsFile::IndexTreeDataSize`]

Returns how many bytes of a descriptor the tree writes to disk: the record's size and its slot, not the cache part; 0
when there is no descriptor (uiSourceSize 0).

### [`CIndexedDescriptorsFile::IndexTreeWriteData`]

Copies the file half of the descriptor pvSource, its size and slot, into the tree's buffer for disk
([`CIndexedDataDescriptor::GetFileDescriptor`]).

- Returns: true.

### [`CIndexedDescriptorsFile::IndexTreeReadData`]

Fills the descriptor pvDest from the bytes the tree read from disk, zeroing the rest, so a descriptor read from disk
says its record isn't cached.

- Returns: false, logging an error and leaving pvDest as it was, if what was read isn't the size of a
  [`SIndexedFileDataDescriptor`].

### [`CIndexedDescriptorsFile::IndexTreeSourceSizeToFile`]

Returns the size in memory that every build writes for a descriptor, 40: sizeof([`CIndexedDataDescriptor`]) on the 64
bit PC.  0 when there is no descriptor (uiSourceSize 0).

### [`CIndexedDescriptorsFile::IndexTreeSourceSizeFromFile`]

Returns sizeof([`CIndexedDataDescriptor`]) on this build, whatever the size written is, or 0 if that is 0.

### [`CIndexedDescriptorsFile::GetIfInMemory`]

Copies oi's descriptor into pcDescriptor, cache part included, if its node is in memory, without loading it.
pcDescriptor may be NULL to ask only whether it is.  [`CIndexedData::IsDirty`] and [`CIndexedData::FlushKey`] use it.

- Returns: false if the node isn't in memory, or oi was removed and the removal isn't written yet.

### [`CIndexedDescriptorsFile::GetSystemMemorySize`]

Returns how many bytes the tree has allocated in memory.

### [`CIndexedDescriptorsFile::GetRootFlags`]

Returns the flags of the tree's root node ([`CIndexTreeEvicting::GetRootFlags`]).

### [`CIndexedDescriptorsFile::Dump`]

Prints the tree.

### [`CIndexedDescriptorsFile::ValidateIndex`]

Checks the tree's structure ([`CIndexTreeEvicting::ValidateIndexTree`]).

- Returns: false if it is broken.
