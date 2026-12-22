## [`CIndexTreeMemoryAccess`]

The typed keys and values of CIndexAccess over a CIndexTreeMemory.  [`CIndexAccess`] gives a tree its typed calls,
PutStringInt, GetLongData, DeleteKey, HasString and the rest, which turn the key and value into bytes and call the
protected Put, Get, Remove and so on that a class derived from it supplies.  This one passes each to the
[`CIndexTreeMemory`] Init gives it.  [`CIndexTreeFileAccess`] does the same for a tree on disk and
[`CIndexTreeEvictingAccess`] for an evicting one, so one test can run the same calls against all three
(TestBaseLib's TestIndexTreeAccess).

The tree is all in memory, so the calls a tree on disk needs do little here: Flush writes nothing, and Evict frees
nothing.

StandardLib's [`CNamedIndexedObjects`] makes one on the stack around each call on its names in memory, and
TestBaseLib's tree tests use it.  The access doesn't own the tree: it is made over a tree already initialised and
killed before it.

### [`CIndexTreeMemoryAccess::mpcTree`]

The tree the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexTreeMemoryAccess::Init`]

Initialises the access over pcTree.

- Returns: true.

### [`CIndexTreeMemoryAccess::Kill`]

Forgets the tree, which it leaves as it is.

- Returns: what [`CIndexAccess::Kill`] returns, true.

### [`CIndexTreeMemoryAccess::Flush`]

Does nothing for the whole tree: it has nothing to write.  The second form, for one key, says whether the key has
data, as Has does; with an access orderer that counts as a use of the key.

- Returns: true; for one key, whether it has data.

### [`CIndexTreeMemoryAccess::NumElements`]

How many keys have data in the tree ([`CIndexTreeMemory::NumElements`]): the count the tree keeps, without a walk.

### [`CIndexTreeMemoryAccess::ValidateIndex`]

Checks the tree's nodes and its count of keys ([`CIndexTreeMemory::ValidateIndexTree`]), logging an error for each
check that fails.

- Returns: whether every check passed.

### [`CIndexTreeMemoryAccess::Dump`]

Prints the tree, with each node's flags and sizes ([`CIndexTreeMemory::Dump`]).

### [`CIndexTreeMemoryAccess::CreateIterator`]

Allocates a [`CIndexTreeMemoryIterator`] over the tree and initialises it.  The caller frees it with FreeIterator.

- Returns: the iterator, not yet started: its first Iterate gives the first key.

### [`CIndexTreeMemoryAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made.

### [`CIndexTreeMemoryAccess::Put`]

Puts the key's data in the tree ([`CIndexTreeMemory::Put`]), replacing any it had.  Data of 0 bytes isn't kept, so
this returns false, but CIndexTreeMemory::Put has by then counted the key in NumElements and made its nodes.

- Returns: false if the key is empty or too long, the data is too long or empty, or a node couldn't be reallocated.

### [`CIndexTreeMemoryAccess::Get`]

Copies the key's data into pvData ([`CIndexTreeMemory::Get`]), cut to uiMaxDataSize bytes unless that is 0.

- `pvData`: gets the data, or NULL to copy none.
- `piDataSize`: gets the data's whole size, or NULL.  When the key has no data it is left as it was.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the key has data.

### [`CIndexTreeMemoryAccess::Remove`]

Removes the key and its data ([`CIndexTreeMemory::Remove`]), and frees the nodes left with no data and no children.

- Returns: false if the key had no data.

### [`CIndexTreeMemoryAccess::Has`]

Whether the key has data in the tree ([`CIndexTreeMemory::HasKey`]).

### [`CIndexTreeMemoryAccess::DataSize`]

Returns the size of the key's data ([`CIndexTreeMemory::GetDataSize`]), or 0 if it has none.

### [`CIndexTreeMemoryAccess::Evict`]

Does nothing: a tree in memory has nothing to evict to.

- Returns: false.
