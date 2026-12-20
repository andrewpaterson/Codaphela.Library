## [`CIndexTreeFileAccess`]

The typed keys and values of CIndexAccess over a CIndexTreeFile, a tree on disk.  [`CIndexAccess`] gives a tree
its typed calls, PutStringInt, GetLongData, DeleteKey, HasString and the rest, which turn the key and value into
bytes and call the protected Put, Get, Remove and so on that a class derived from it supplies.  This one passes each
to the [`CIndexTreeFile`] Init gives it.  [`CIndexTreeEvictingAccess`] does the same for a [`CIndexTreeEvicting`],
and [`CIndexTreeMemoryAccess`] for a tree in memory, so one test can run the same calls against all three
(TestBaseLib's TestIndexTreeAccess).

Only TestBaseLib uses it.  The access doesn't own the tree: the caller Inits the tree first, with its
[`CDurableFileController`] begun, Kills the access before the tree, and ends the controller's bracket itself.

### [`CIndexTreeFileAccess::mpcTree`]

The tree the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexTreeFileAccess::Init`]

Initialises the access over pcTree.

- Returns: true.

### [`CIndexTreeFileAccess::Kill`]

Forgets the tree, which it leaves as it is: it neither flushes nor kills it.

- Returns: what [`CIndexAccess::Kill`] returns, true.

### [`CIndexTreeFileAccess::Flush`]

Writes every change the tree holds to its files ([`CIndexTreeFile::Flush`]), if it isn't write through.  A write
through tree has written each change already, and CIndexTreeFile::Flush refuses one with an error, so this returns
true for it without calling it.  The second form flushes one key: it calls [`CIndexTreeFile::Flush`] with the key
whatever the tree is, so on a write through tree it logs an error and fails.

- Returns: false if a write failed; for one key, also if it isn't in memory or the tree is write through.

### [`CIndexTreeFileAccess::NumElements`]

How many keys have data in the tree ([`CIndexTreeFile::NumElements`]).  It walks the whole tree to count them,
reading from its files every node that isn't in memory, and leaves them in memory.

### [`CIndexTreeFileAccess::ValidateIndex`]

Checks the tree's nodes ([`CIndexTreeFile::ValidateIndexTree`]) if every change has been written to its files.  A
tree with changes not yet written isn't checked.

- Returns: true if the tree has unwritten changes, else whether the check passed.

### [`CIndexTreeFileAccess::Dump`]

Prints the tree, with each node's flags and sizes ([`CIndexTreeFile::Dump`]).

### [`CIndexTreeFileAccess::CreateIterator`]

Allocates a [`CIndexTreeFileIterator`] over the tree and initialises it.  The caller frees it with FreeIterator.

- Returns: the iterator, not yet started: its first Iterate gives the first key.

### [`CIndexTreeFileAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made.

### [`CIndexTreeFileAccess::GetTree`]

Returns the tree the calls go to.

### [`CIndexTreeFileAccess::Put`]

Puts the key's data in the tree ([`CIndexTreeFile::Put`]), replacing any it had.

- Returns: false if the key or data is too long, the node couldn't be made, or a write through tree couldn't write
  the change.

### [`CIndexTreeFileAccess::Get`]

Copies the key's data into pvData ([`CIndexTreeFile::Get`]), cut to uiMaxDataSize bytes unless that is 0.

- `pvData`: gets the data, or NULL to copy none.
- `puiDataSize`: gets the data's whole size, or NULL.  When the key has no data it gets an uninitialised value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has data.

### [`CIndexTreeFileAccess::Remove`]

Removes the key and its data ([`CIndexTreeFile::Remove`]).

- Returns: false if the key had no data, or the removal couldn't be made.

### [`CIndexTreeFileAccess::DataSize`]

Returns the size of the key's data ([`CIndexTreeFile::GetDataSize`]), or 0 if it has none.

### [`CIndexTreeFileAccess::Has`]

Whether the key has data in the tree ([`CIndexTreeFile::HasKey`]).

### [`CIndexTreeFileAccess::Evict`]

Frees the key's node from memory ([`CIndexTreeFile::Evict`]), writing its changes first if the tree isn't write
through.  [`CIndexTreeFile::EvictNode`] then frees each node above it that has no data and no children left in
memory, up to the first that has.

- Returns: false if the key's node isn't in memory, has children in memory, or couldn't be written.
