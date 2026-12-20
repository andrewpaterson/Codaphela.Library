## [`CIndexTreeEvictingAccess`]

The typed keys and values of CIndexAccess over a CIndexTreeEvicting.  [`CIndexAccess`] gives a tree its typed calls,
PutStringInt, GetLongData, DeleteKey, HasString and the rest, which turn the key and value into bytes and call the
protected Put, Get, Remove and so on that a class derived from it supplies.  This one passes each to the
[`CIndexTreeEvicting`] Init gives it, which evicts keys from memory after a call when the tree's nodes take more
memory than its cutoff.  [`CIndexTreeFileAccess`] is the same over a [`CIndexTreeFile`], which never evicts by itself.

Only TestBaseLib uses it.  The access doesn't own the tree: the caller Inits the tree first, with its
[`CDurableFileController`] begun, Kills the access before the tree, and ends the controller's bracket itself.

### [`CIndexTreeEvictingAccess::mpcTree`]

The tree the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexTreeEvictingAccess::Init`]

Initialises the access over pcTree.

- Returns: true.

### [`CIndexTreeEvictingAccess::Kill`]

Forgets the tree, which it leaves as it is: it neither flushes nor kills it.

- Returns: what [`CIndexAccess::Kill`] returns, true.

### [`CIndexTreeEvictingAccess::Flush`]

Writes every change the tree holds to its files ([`CIndexTreeEvicting::Flush`]), if it isn't write through.  A write
through tree has written each change already, and [`CIndexTreeFile::Flush`] refuses one with an error, so this
returns true for it without calling it.  The second form flushes one key: it calls CIndexTreeEvicting::Flush with the
key whatever the tree is, so on a write through tree it logs an error and fails.

- Returns: false if a write failed; for one key, also if it isn't in memory or the tree is write through.

### [`CIndexTreeEvictingAccess::NumElements`]

How many keys have data in the tree ([`CIndexTreeEvicting::NumElements`]).  It counts them by iterating over the
whole tree, which reads every node from its files and evicts as it goes.

### [`CIndexTreeEvictingAccess::ValidateIndex`]

Checks the tree's nodes ([`CIndexTreeEvicting::ValidateIndexTree`]) if every change has been written to its files.  A
tree with changes not yet written isn't checked.

- Returns: true if the tree has unwritten changes, else whether the check passed.

### [`CIndexTreeEvictingAccess::Dump`]

Prints the tree, with each node's flags and sizes ([`CIndexTreeEvicting::Dump`]).

### [`CIndexTreeEvictingAccess::CreateIterator`]

Allocates a [`CIndexTreeFileIterator`] over the tree's [`CIndexTreeFile`] and initialises it.  The caller frees it
with FreeIterator.  The iterator goes to the CIndexTreeFile directly, so iterating evicts nothing: every node it
reads stays in memory until a later call on the evicting tree evicts.

- Returns: the iterator, not yet started: its first Iterate gives the first key.

### [`CIndexTreeEvictingAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made.

### [`CIndexTreeEvictingAccess::Put`]

Puts the key's data in the tree ([`CIndexTreeEvicting::Put`]), replacing any it had, then evicts if the tree is over
its cutoff, keeping this key.

- Returns: false if the key or data is too long, the node couldn't be made, or a write through tree couldn't write
  the change.

### [`CIndexTreeEvictingAccess::Get`]

Copies the key's data into pvData ([`CIndexTreeEvicting::Get`]), cut to uiMaxDataSize bytes unless that is 0, then
evicts if the tree is over its cutoff, keeping this key.

- `pvData`: gets the data, or NULL to copy none.
- `puiDataSize`: gets the data's whole size, or NULL.  When the key has no data it gets an uninitialised value.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has data.

### [`CIndexTreeEvictingAccess::Remove`]

Removes the key and its data ([`CIndexTreeEvicting::Remove`]), then evicts if the tree is over its cutoff.

- Returns: false if the key had no data, or the removal couldn't be made.

### [`CIndexTreeEvictingAccess::DataSize`]

Returns the size of the key's data ([`CIndexTreeEvicting::GetDataSize`]), or 0 if it has none, then evicts if the
tree is over its cutoff, keeping this key.

### [`CIndexTreeEvictingAccess::Has`]

Whether the key has data in the tree ([`CIndexTreeEvicting::HasKey`]).  When it has, the tree then evicts if it is
over its cutoff, keeping this key.

### [`CIndexTreeEvictingAccess::Evict`]

Frees the key's node from memory ([`CIndexTreeEvicting::Evict`]), whatever the cutoff.  The tree first tells its
eviction callback, if it has one and the key has data, and evicts nothing if the callback refuses.

- Returns: false if the key's node isn't in memory, the callback refused, or the node couldn't be freed.
