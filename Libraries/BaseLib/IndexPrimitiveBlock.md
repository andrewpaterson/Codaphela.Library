## [`CIndexPrimitiveBlock`]

CIndexBlock with keys of type M, each key's value a block of any size.  M is the class template's parameter, meant
for an integer, an enum or a pointer: each call passes the sizeof(M) bytes of the key to the [`CIndexBlock`] form of
the same name.  A struct as M would have its padding in the key, so the keys of two equal structs could differ.

The keys are walked in the order of their bytes, as stored: on a little-endian machine an integer's lowest byte comes
first, so the walk isn't in the integers' order.  [`CIndexPrimitiveTemplate`] is this class with each value of one
type.  Nothing outside TestBaseLib (TestIndexBlockPrimitiveBlock) declares one of its own.

### [`CIndexPrimitiveBlock::Get`]

Finds the value of the key sData ([`CIndexBlock::Get`]).  The value isn't copied: what is handed back is its block in
the index.

- `sData`: the key.
- `ppvData`: gets the value's block, or NULL.
- `piDataSize`: gets the value's size, or NULL.
- Returns: the three argument form, whether the key has a value; the one argument form, the block, or NULL.

### [`CIndexPrimitiveBlock::Put`]

Puts a value of iDataSize bytes for the key sData ([`CIndexBlock::Put(uint8*, size, size)`],
[`CIndexBlock::Put(uint8*, size, const void*, size)`]), freeing any value it had.  The two argument form leaves the
block uninitialised for the caller to fill; the three argument form copies pvData into it.

- `sData`: the key.
- `pvData`: the value's bytes to copy.
- `iDataSize`: the value's size.
- Returns: the block, or whether it was made.  As with CIndexBlock::Put, a block the tree refused (which a key of
  sizeof(M) bytes is only if M is larger than the tree's most key size) is returned all the same.

### [`CIndexPrimitiveBlock::Remove`]

Removes the key sData and frees its value ([`CIndexBlock::Remove`]).

- Returns: false if the key had no value.

### [`CIndexPrimitiveBlock::DataSize`]

Returns the size of the value of the key sData, or 0 if it has none.

### [`CIndexPrimitiveBlock::HasKey`]

Whether the key sData has a value.

### [`CIndexPrimitiveBlock::StartIteration`]

Starts a walk of the keys in the order of their bytes ([`CIndexBlock::StartIteration`], the
[`SIndexTreeMemoryUnsafeIterator`] form), and hands back the first key and its value.

- `psIterator`: keeps the walk's place, for Iterate.
- `ppvData`: gets the value's block, or NULL.
- `puiDataSize`: gets the value's size, or NULL.
- `psDestKey`: gets the key, or NULL.
- Returns: false if the index is empty.

### [`CIndexPrimitiveBlock::Iterate`]

Moves the walk StartIteration started on to the next key, and hands back the key and its value as StartIteration
does.  Putting or removing keys between steps breaks the walk.

- Returns: false when there are no more keys.
