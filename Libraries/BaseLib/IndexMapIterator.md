## [`CIndexMapIterator`]

The CMapIterator a CIndexMapAccess makes: walks its CIndexBlock in key order.  [`CIndexMapAccess::CreateIterator`]
allocates one, and [`CMapIterator::Iterate`] hands back each key's value in turn, the order of the keys' bytes,
then NULL.  It walks with an [`SIndexTreeMemoryUnsafeIterator`], which points at the node it is at: putting or
removing keys during the walk breaks it.

It doesn't own the index.  Only TestBaseLib's TestIndexBlockMapIterator uses it, directly and through
CIndexMapAccess.

### [`CIndexMapIterator::mpcIndex`]

The index walked.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexMapIterator::mbStarted`]

Whether Iterate has been called since Init: the first call starts the walk, the later ones move it on.

### [`CIndexMapIterator::msIter`]

Where the walk is: the node it is at and the next child to look at.  The first Iterate sets it.

### [`CIndexMapIterator::Init`]

Initialises the iterator over pcIndex, not yet started.

### [`CIndexMapIterator::Kill`]

Forgets the index, which it leaves as it is.  [`CIndexMapAccess::FreeIterator`] calls it, then frees the iterator.

### [`CIndexMapIterator::Iterate`]

Hands back the next key's value: the first key's at the first call ([`CIndexBlock::StartIteration`]), the next key's
after ([`CIndexBlock::Iterate`]).  The value isn't copied.  It isn't clear from the code what a call after the walk
has ended does; TestIndexBlockMapIterator makes one, which returns NULL.

- `piDataSize`: gets the value's size, or NULL.
- `pvDestKey`: gets the key's bytes, ended with a 0 if there is room, or NULL.
- `puiKeySize`: gets the key's size, or NULL.
- `uiMaxKeySize`: the room at pvDestKey.
- Returns: the value's block, or NULL when there are no more keys.
