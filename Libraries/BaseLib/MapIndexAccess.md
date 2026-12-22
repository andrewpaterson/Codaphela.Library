## [`CMapIndexAccess`]

The typed keys and values of CIndexAccess over a CMapBlock.  [`CIndexAccess`] gives an index its typed calls,
PutStringInt, GetLongData, DeleteKey, HasString and the rest, which turn the key and value into bytes and call the
protected Put, Get, Remove and so on that a class derived from it supplies.  This one passes each to the
[`CMapBlock`] Init gives it, so that a test written against CIndexAccess runs over the sorted map as it does over the
index trees ([`CIndexTreeMemoryAccess`], [`CIndexTreeFileAccess`], [`CIndexTreeEvictingAccess`]).

Only TestBaseLib uses it, in its index access and map block tests.  The access
doesn't own the map: the caller Inits the map first, with the key compare it wants, and Kills it after the access.
A text key goes in as its characters without the terminator ([`StrKeySize`]), so a map Init'd with
[`CMapBlock::Init(bool)`], whose keys are compared by their bytes, is the one that suits it.

A map has nothing to flush, evict or check, so those calls do nothing.  It makes no iterator: CreateIterator returns
NULL, so code that walks an index through CIndexAccess can't walk a map this way ([`CMapMapAccess`] can).

### [`CMapIndexAccess::mpcMap`]

The map the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CMapIndexAccess::Init`]

Initialises the access over the map given ([`CIndexAccess::Init`] does nothing).  The parameter is declared
`mpcMap` in the header and `pcMap` in the body.

### [`CMapIndexAccess::Kill`]

Forgets the map, which it leaves as it is.

- Returns: what [`CIndexAccess::Kill`] returns, true.

### [`CMapIndexAccess::Flush`]

Does nothing: a map is only in memory.  The second form, given a key, says whether the map has it.

- Returns: true; for one key, whether the map has it.

### [`CMapIndexAccess::NumElements`]

How many keys the map holds ([`CMapBlock::NumElements`]).

### [`CMapIndexAccess::ValidateIndex`]

Checks nothing.

- Returns: true.

### [`CMapIndexAccess::Dump`]

Prints the map through [`CMapBlock::Dump`], which prints only how many nodes each of its sorted array's parts holds,
not the keys or values.

### [`CMapIndexAccess::CreateIterator`]

Makes no iterator.

- Returns: NULL.

### [`CMapIndexAccess::FreeIterator`]

Does nothing: CreateIterator never makes an iterator to free.

### [`CMapIndexAccess::Put`]

Puts a copy of the key and data in the map ([`CMapBlock::Put`]).  A map Init'd to overwrite replaces a key it has;
one that doesn't logs an error and keeps the old data.

- Returns: false if the key is longer than [`MAX_KEY_SIZE`], is there already and the map doesn't overwrite, or the
  node couldn't be allocated.

### [`CMapIndexAccess::Get`]

Copies the key's data into pvData, cut to uiMaxDataSize bytes unless that is 0.  Text cut short isn't given a
terminator.  pvData must not be NULL when the key is there: the copy into it isn't checked, where the index trees'
accesses take NULL to copy nothing.

- `pvData`: gets the data.
- `piDataSize`: gets the data's whole size, or NULL; left as it was if the key isn't there.
- `uiMaxDataSize`: the most bytes to copy, 0 for no limit.
- Returns: whether the map has the key.

### [`CMapIndexAccess::DataSize`]

Returns the size of the key's data ([`CMapBlock::DataSize`]), or 0 if the map hasn't the key.

### [`CMapIndexAccess::Remove`]

Removes the key and frees its node ([`CMapBlock::Remove`]), telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key.

### [`CMapIndexAccess::Has`]

Whether the map has the key ([`CMapBlock::HasKey`]).

### [`CMapIndexAccess::Evict`]

Evicts nothing: a map can't drop a key from memory and keep it.

- Returns: false.
