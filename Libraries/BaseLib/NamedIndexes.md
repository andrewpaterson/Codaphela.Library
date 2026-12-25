## [`CNamedIndexes`]

A tree on disk from a name to its OIndex: the Codabase's names.  [`CNamedIndexedData`] holds one beside
its [`CIndexedData`]: the indexed data finds a record by its [`OIndex`], and this finds the [`OIndex`] by the record's
name.  Each name is a key of a [`CIndexTreeEvicting`], its bytes as written (no ending zero, not reversed, so names that
start alike share nodes), and its data is the 8 byte [`OIndex`].  The tree keeps the nodes it has used in memory up to
the config's cache size and evicts the rest; its files are in the config's subdirectory of a
[`CDurableFileController`]'s directories, so they are written only inside the controller's Begin and End.

The name's direction back, from an [`OIndex`] to its name, isn't here: [`CNamedIndexedData`] keeps the name at the
start of the record ([`CNamedIndexedHeader`]).  Keeping the two agreeing is [`CNamedIndexedData`]'s work.

There are three ways to store a name, which differ in what they expect to be there already:

- Add: the name mustn't exist yet.
- Set: the name must exist already; its index is replaced.  Nothing calls it but the tests.
- Put: either; the name is added or its index replaced.  Nothing calls it: [`CNamedIndexedData`] uses Add, Get and
  Remove.

CNamedIndexes is the tree's data callback ([`CIndexTreeFileDataCallback`]): the three IndexTree functions say how
the [`OIndex`] is written to the tree's files and read back.  It is also a [`CIndexTreeEvictionCallback`], though
Init gives the tree the config's callback, not this one.

### [`CNamedIndexes::mcIndexTree`]

The tree from each name to its [`OIndex`], initialised by Init from the config.

### [`CNamedIndexes::mcConfig`]

Whether Kill kills and frees the config, as the [`CLifeInit`] given to Init said, and whether it has been killed
(ValidateConfigKilled reads it).

### [`CNamedIndexes::mpcConfig`]

The config Init was given, kept until Kill.

### [`CNamedIndexes::Init`]

Takes the config and initialises the tree from it: its subdirectory, cache size, eviction callback, strategy
and data orderer, with this as the tree's data callback and keys not reversed.

- `pcController`: the durable file controller whose directories hold the files.
- `cConfig`: the config, and whether Kill is to kill and free it.
- Returns: false, logged, if the tree couldn't be read ([`CIndexTreeFile::Init`]).  Kill it all the same.

### [`CNamedIndexes::Kill`]

Kills the tree, then the config.  [`CIndexTreeFile::Kill`] refuses, logging an error and freeing nothing, unless
the controller's bracket has ended and the tree has been flushed.

### [`CNamedIndexes::Add`]

Adds szName with the index oi, failing if the name is already there.  It logs an error and returns false for a NULL
or empty name, for oi [`INVALID_O_INDEX`] or [`NULL_O_INDEX`], and for a name already there.  The form with
iNameLength takes that many bytes of szName as the name, which needn't end there; the others take the whole string.

- Returns: false if it wasn't added.

### [`CNamedIndexes::AddError`]

Logs why Add refused a name, with the name's iNameLength bytes, and returns false.

- `szReason`: the reason, as a sentence.

### [`CNamedIndexes::Set`]

Sets the index of a name already there.  It logs an error for a name that isn't, and for a NULL or empty one.  Neither
form checks that oi is a valid index.

- Returns: false if the index wasn't set.

### [`CNamedIndexes::Put`]

Adds szName with the index oi, or replaces its index if it is there.  It logs an error for a NULL or empty name,
and doesn't check that oi is a valid index.

- Returns: false if it couldn't be put.

### [`CNamedIndexes::Get`]

Returns the index of szName, reading it from the files if it isn't in memory.

- Returns: [`INVALID_O_INDEX`] if the name isn't there, or is NULL or empty.

### [`CNamedIndexes::Remove`]

Takes szName out of the tree.

- Returns: false if the name wasn't there or is NULL.

### [`CNamedIndexes::NumElements`]

How many names there are, counted by iterating over every one ([`CIndexTreeEvicting::NumElements`]): it reads the
whole tree through the cache, evicting as it goes.

### [`CNamedIndexes::NumUnread`]

Returns how many times a node of the tree couldn't be read ([`CIndexTreeFile::NumUnread`]).

### [`CNamedIndexes::NumElementsCached`]

How many names are in memory now.

### [`CNamedIndexes::Flush`]

Writes the changes kept in memory to the files ([`CIndexTreeFile::Flush`]).

- Returns: false if a write failed.

### [`CNamedIndexes::StartIteration`]

Starts a walk over the names in the order of their bytes, and gets the first.

- `psIterator`: where the walk is; Iterate takes it on.  Kill it ([`SIndexTreeFileIterator::Kill`]) if the walk is
  stopped before its end.
- `szKey`: gets the name, ended with a zero, or "" if there are none; NULL not to get it.  It must hold
  [`MAX_KEY_SIZE`] + 1 bytes.
- `poi`: gets the name's index, or [`INVALID_O_INDEX`] if there are none; NULL not to get it.
- Returns: false if there are no names.

### [`CNamedIndexes::Iterate`]

Gets the next name of a walk StartIteration began, as StartIteration does.

- Returns: false when there are no more names.

### [`CNamedIndexes::FinishIterated`]

Finishes what the index tree gave for StartIteration and Iterate: writes a zero after the name in szKey.  When the
walk has ended it makes szKey empty and sets poi to [`INVALID_O_INDEX`].

- `bExists`: whether the walk came to a name.
- `szKey`: the name's characters, iKeySize of them; NULL if not wanted.
- `poi`: the name's index; NULL if not wanted.
- Returns: bExists.

### [`CNamedIndexes::IndexTreeNodeEvicted`]

Checks that the data evicted is an [`OIndex`], logging an error if it isn't.  The tree doesn't call it (Init gives
the tree the config's callback), so it is called only if a config is given this CNamedIndexes as its callback,
which none is.

- Returns: false, keeping the node in memory, if the data isn't 8 bytes.

### [`CNamedIndexes::IndexTreeDataSize`]

How many bytes the tree's files keep for data of uiSourceSize bytes: the size of an [`OIndex`], or 0 for no data.

### [`CNamedIndexes::IndexTreeWriteData`]

Copies the [`OIndex`] from the tree's node into the buffer written to its file.

- Returns: true.

### [`CNamedIndexes::IndexTreeReadData`]

Copies the [`OIndex`] read from the tree's file into the node, zeroing the rest of the node's data first.

- Returns: false, logging an error, if the file has more bytes of data than the node has room for.

### [`CNamedIndexes::GetSystemMemorySize`]

How many bytes the tree's nodes take in memory, the allocator's own headers included: what is compared with the
cache size.

### [`CNamedIndexes::GetUserMemorySize`]

How many bytes the tree's nodes take in memory, without the allocator's headers.  Nothing calls it.

### [`CNamedIndexes::GetRootFlags`]

Returns the flags of the tree's root node.  Nothing calls it.  Its counterpart for the index tree,
[`CIndexedData::GetRootFlags`], is called only by a test.

### [`CNamedIndexes::DumpIndex`]

Writes the tree's nodes to the debug output ([`CIndexTreeEvicting::Dump`]).

### [`CNamedIndexes::ValidateIndex`]

Checks the tree's nodes are consistent ([`CIndexTreeFile::ValidateIndexTree`]), logging what is wrong.  It reads
every node not in memory from the files and doesn't evict, so afterwards the whole tree is in memory, past the cache
size, until the next touch of a name evicts down to it.  Nothing calls it.

- Returns: false if they aren't.

### [`CNamedIndexes::ValidateConfigInitialised`]

Checks that Init took a config: that the config's [`CLife`] is initialised and holds it.

- Returns: false, logging an error, if it isn't.

### [`CNamedIndexes::ValidateConfigKilled`]

Checks that Kill killed the config and forgot it.

- Returns: false, logging an error, if it didn't.
