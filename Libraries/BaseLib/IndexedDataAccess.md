## [`CIndexedDataAccess`]

A CIndexAccess over a CIndexedData, its keys 8-byte OIndexes.  [`CIndexAccess`] gives typed calls (PutLongInt,
GetLongString, PutKeyData and the rest) over a handful of virtual functions; this class implements those functions on a
[`CIndexedData`] it is given and doesn't own.  A key must be 8 bytes, read as an [`OIndex`]: the Long calls and the Key
calls with an 8-byte key work, and the Short and Int calls, whose keys are smaller, fail.  So do the String calls,
unless the string is exactly 8 characters long: those are then read as the OIndex.  Index 0 and -1 aren't valid
OIndexes, so neither works as a key.

It can't iterate (CreateIterator returns NULL), and flushing one key always fails.  Only the tests use it
(TestIndexedData.cpp).

### [`CIndexedDataAccess::mpcIndexData`]

The indexed data the calls go to.  Init sets it and Kill clears it.

### [`CIndexedDataAccess::Init`]

Initialises the access over pcIndexData, which it doesn't own.

- Returns: true.

### [`CIndexedDataAccess::Kill`]

Forgets the indexed data, without killing it, and kills the access ([`CIndexAccess::Kill`]).

- Returns: what CIndexAccess::Kill returns.

### [`CIndexedDataAccess::Flush`]

`Flush()` flushes the indexed data, keeping its data cache ([`CIndexedData::Flush`]), and returns false if a write
failed.  The protected `Flush(puiKey, iKeySize)` writes one key's record and descriptor ([`CIndexedData::FlushKey`]),
and returns false if a write failed, the key's descriptor isn't in memory or iKeySize isn't an [`OIndex`]'s.

### [`CIndexedDataAccess::NumElements`]

How many records the indexed data holds.  It walks the whole descriptor tree to count them
([`CIndexedData::NumIndices`]).

### [`CIndexedDataAccess::ValidateIndex`]

Checks the indexed data's descriptor tree ([`CIndexedData::ValidateIndex`]).

- Returns: false if it is broken.

### [`CIndexedDataAccess::Dump`]

Prints the indexed data's descriptor tree.

### [`CIndexedDataAccess::CreateIterator`]

Returns NULL: iterating isn't supported.

### [`CIndexedDataAccess::FreeIterator`]

Does nothing: CreateIterator makes no iterator.

### [`CIndexedDataAccess::Put`]

Sets the record at the key to iDataSize bytes, adding it if there is none ([`CIndexedDataCommon::Put`]).

- Returns: false if the key isn't 8 bytes or the write failed.

### [`CIndexedDataAccess::Get`]

Copies the record at the key into pvData and sets piDataSize to its size.

- `uiMaxDataSize`: the most bytes copied, 0 for all.
- Returns: false if the key isn't 8 bytes or has no record, or, logging an error, if the record is larger than a
  [`size`] holds.

### [`CIndexedDataAccess::DataSize`]

Returns the size of the record at the key, or 0 if the key isn't 8 bytes, has no record, or the size is larger than
a [`size`] holds.

### [`CIndexedDataAccess::Remove`]

Removes the record at the key ([`CIndexedDataCommon::Remove`]).

- Returns: false if the key isn't 8 bytes or has no record.

### [`CIndexedDataAccess::Has`]

Whether the key is 8 bytes and holds a record.

### [`CIndexedDataAccess::Evict`]

Takes the key's descriptor out of the tree's memory, and with it the record out of the data cache
([`CIndexedData::EvictKey`]).

- Returns: false if the key isn't 8 bytes, its descriptor isn't in memory, or the eviction failed.
