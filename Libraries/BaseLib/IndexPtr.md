## [`CIndexPtr`]

CIndexBlock with keys of bytes and pointers as values.  It is a [`CIndexTemplate`] whose D is a void*: each key's
value is a block holding one pointer, which the index keeps but doesn't own or free.  Its Put takes the pointer to
keep, where CIndexTemplate's copies the bytes its argument points at.

Its two walks hand back different things through the same void** argument.  The [`SIndexTreeMemoryUnsafeIterator`]
forms give where the pointer is kept, so the caller reads the pointer through it; the [`SIndexTreeMemoryIterator`]
forms give the pointer itself.  TestBaseLib's TestIndexPtrIterate walks both ways.  Nothing outside TestBaseLib uses
it.

### [`CIndexPtr::GetPtr`]

Returns the pointer kept for the key iKeySize bytes long at puiKey, or NULL if the key has none.  A NULL kept for a
key reads the same as no key: HasKey tells them apart.

### [`CIndexPtr::Put`]

Keeps a pointer for the key, freeing the block of any it had.  The three argument form keeps pvData itself; the two
argument form leaves the pointer uninitialised and returns where it is kept, for the caller to set.

- `pvData`: the pointer to keep.
- Returns: where the pointer is kept, or whether it was kept.  As with [`CIndexBlock::Put(uint8*, size, size)`], a
  key the tree refused (an empty one, or one longer than its most) is reported as kept.

### [`CIndexPtr::StartIteration`]

Starts a walk of the keys in the order of their bytes ([`CIndexBlock::StartIteration`]), and hands back the first key
and its pointer.

- `psIterator`: keeps the walk's place, for Iterate.
- `pvDestKey`: gets the key's bytes, ended with a 0 if there is room, or NULL.
- `puiKeySize`: gets the key's size, or NULL.
- `uiMaxKeySize`: the room at pvDestKey.
- `ppvData`: with an [`SIndexTreeMemoryUnsafeIterator`], gets where the pointer is kept; with an
  [`SIndexTreeMemoryIterator`], gets the pointer.
- Returns: false if the index is empty.

### [`CIndexPtr::Iterate`]

Moves the walk StartIteration started on to the next key, and hands back the key and its pointer as StartIteration
does.

- Returns: false when there are no more keys.
