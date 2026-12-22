## [`CIndexMapAccess`]

A CMapAccess over a CIndexBlock.  [`CMapAccess`] gives typed calls (PutIntInt, GetStringData, DeleteLong and the rest)
that turn a key and value into bytes and call the protected Put, Get, Remove, Has and DataSize; this class passes each
to the [`CIndexBlock`] Init gives it, which keeps each value in a block of its own.  So a Put returns the value's
block, and a Get returns it, valid until the key is put again or removed.  [`CMapMapAccess`] does the same over a
[`CMapBlock`], and TestBaseLib's TestMapAccess makes the same calls through both.

The access doesn't own the index: the caller Inits the index first and Kills the access before it.  Only TestBaseLib
uses it (TestMapAccess, TestIndexBlock).

A Put the index refuses still looks made.  [`CIndexBlock::Put(uint8*, size, size)`] returns its block even when the
tree didn't take the key (an empty key, such as PutStringInt's for "", or one longer than the tree's most), so Put
copies the value into a block nothing holds and returns it.

### [`CIndexMapAccess::mpcIndex`]

The index the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexMapAccess::Init`]

Initialises the access over pcIndex.

### [`CIndexMapAccess::Kill`]

Forgets the index, which it leaves as it is.

### [`CIndexMapAccess::NumElements`]

How many keys have values in the index ([`CIndexBlock::NumElements`]).

### [`CIndexMapAccess::Dump`]

Calls [`CIndexBlock::Dump`], which prints nothing.

### [`CIndexMapAccess::CreateIterator`]

Allocates a [`CIndexMapIterator`] over the index and initialises it.  The caller frees it with FreeIterator.

- Returns: the iterator, not yet started: its first Iterate gives the first key's value.

### [`CIndexMapAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made ([`SafeKill`]).

### [`CIndexMapAccess::Put`]

Allocates a block of uiDataSize bytes in the index for the key ([`CIndexBlock::Put(uint8*, size, size)`]), freeing
any value it had, and copies pvData into it.

- Returns: the block, or NULL if it couldn't be allocated; a block the tree refused is returned all the same.

### [`CIndexMapAccess::Get`]

Finds the key's value in the index ([`CIndexBlock::Get`]).  The value isn't copied.

- `puiDataSize`: gets the value's size, or NULL.
- Returns: the value's block, or NULL if the key has none.

### [`CIndexMapAccess::DataSize`]

Returns the size of the key's value ([`CIndexBlock::DataSize`]), or 0 if it has none.

### [`CIndexMapAccess::Remove`]

Removes the key and frees its value ([`CIndexBlock::Remove`]).

- Returns: false if the key had no value.

### [`CIndexMapAccess::Has`]

Whether the key has a value in the index ([`CIndexBlock::HasKey`]).
