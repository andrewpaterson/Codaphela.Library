## [`CMapMapAccess`]

The typed keys and values of CMapAccess over a CMapBlock.  [`CMapAccess`] gives a map its typed calls, PutIntString,
GetLongData, DeleteKey, HasString and the rest, which turn the key and value into bytes and call the protected Put,
Get, Remove and so on that a class derived from it supplies.  This one passes each to the [`CMapBlock`] Init gives
it.  [`CIndexMapAccess`] is the same over an index tree, so a test written against CMapAccess runs over both.

Unlike [`CMapIndexAccess`], which copies a value out, a CMapAccess hands back a pointer to the value where the map
holds it: Put returns where the copy went, and Get where the value is.  Such a pointer lasts until the key is put
again or removed.

Only TestBaseLib uses it, in its map access and map block tests.  The access doesn't own the map: the caller Inits
the map first, with the key compare it wants, and Kills it after the access.  A text key goes in as its characters
without the terminator ([`StrKeySize`]), so a map Init'd with [`CMapBlock::Init(bool)`], whose keys are compared
by their bytes, is the one that suits it.

### [`CMapMapAccess::mpcMap`]

The map the calls go to.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CMapMapAccess::Init`]

Initialises the access over pcMap.

### [`CMapMapAccess::Kill`]

Forgets the map, which it leaves as it is.

### [`CMapMapAccess::NumElements`]

How many keys the map holds ([`CMapBlock::NumElements`]).

### [`CMapMapAccess::Dump`]

Prints the map through [`CMapBlock::Dump`], which prints only how many nodes each of its sorted array's parts holds,
not the keys or values.

### [`CMapMapAccess::CreateIterator`]

Allocates a [`CMapMapIterator`] over the map and initialises it.  The caller frees it with FreeIterator.

- Returns: the iterator, not yet started: its first Iterate gives the first key.

### [`CMapMapAccess::FreeIterator`]

Kills and frees an iterator CreateIterator made ([`SafeKill`]).

### [`CMapMapAccess::Put`]

Makes room for the key's data in the map ([`CMapBlock::Put`]) and copies uiDataSize bytes of pvData into it.  A map
Init'd to overwrite replaces a key it has; one that doesn't logs an error and keeps the old data.  pvData must not be
NULL unless uiDataSize is 0: the copy from it isn't checked.

- Returns: the value where the map holds it; NULL if the key is longer than [`MAX_KEY_SIZE`], is there already and
  the map doesn't overwrite, or the node couldn't be allocated.

### [`CMapMapAccess::Get`]

Finds the key's data ([`CMapBlock::Get`]).

- `puiDataSize`: gets the data's size; may be NULL.  It is left as it was if the key isn't there.
- Returns: the value where the map holds it, or NULL if the map hasn't the key.

### [`CMapMapAccess::DataSize`]

Returns the size of the key's data ([`CMapBlock::DataSize`]), or 0 if the map hasn't the key.

### [`CMapMapAccess::Remove`]

Removes the key and frees its node ([`CMapBlock::Remove`]), telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key.

### [`CMapMapAccess::Has`]

Whether the map has the key ([`CMapBlock::HasKey`]).
