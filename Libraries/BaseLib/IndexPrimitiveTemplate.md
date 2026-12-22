## [`CIndexPrimitiveTemplate`]

CIndexBlock with keys of type M and values of type D.  M and D are the class template's parameters: each key is the
sizeof(M) bytes of an M ([`CIndexPrimitiveBlock`]), and each value a block of sizeof(D) bytes, which stays where it is
until its key is put again or removed.  The values are copied as bytes: no constructor, Init or Kill of D is called,
so a D that holds memory is killed by its owner before the index is.

CppCompilerLib's [`CNameMap`] keeps its values in a `CIndexPrimitiveTemplate<int64, D>`, from each name's ID to its
value: [`CNameMap::AddEntry`] puts an uninitialised D and returns it for its caller to Init in place, and
[`CNameMap::Kill`] walks the values, killing each, before it kills the index.  TestBaseLib's
TestIndexBlockPrimitiveTemplate tests it.

### [`CIndexPrimitiveTemplate::Get`]

Finds the value of the key sData.  The value isn't copied: what is handed back is where it is in the index.

- `sData`: the key.
- `ppsData`: gets the value.
- Returns: the two argument form, whether the key has a value; the one argument form, the value, or NULL.

### [`CIndexPrimitiveTemplate::Put`]

Puts a value of sizeof(D) bytes for the key sData, freeing any value it had.  The one argument form leaves it
uninitialised for the caller to fill; the two argument form copies psData's bytes into it.

- `sData`: the key.
- `psData`: the value to copy.
- Returns: the value, or whether it was made.  As with [`CIndexBlock::Put(uint8*, size, size)`], a value the tree
  refused is returned all the same.

### [`CIndexPrimitiveTemplate::StartIteration`]

Starts a walk of the keys in the order of their bytes, and hands back the first key and its value
([`CIndexPrimitiveBlock::StartIteration`]).  An integer key's bytes are stored lowest first on a little-endian
machine, so the walk isn't in the integers' order.

- `psIterator`: keeps the walk's place, for Iterate.
- `ppsData`: gets the value, or NULL.
- `psDestKey`: gets the key, or NULL.
- Returns: false if the index is empty.

### [`CIndexPrimitiveTemplate::Iterate`]

Moves the walk StartIteration started on to the next key, and hands back the key and its value as StartIteration
does.  Putting or removing keys between steps breaks the walk.

- Returns: false when there are no more keys.
