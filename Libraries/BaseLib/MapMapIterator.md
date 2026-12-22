## [`CMapMapIterator`]

The CMapIterator a CMapMapAccess makes: walks a CMapBlock's keys and values.  [`CMapIterator`] is the walk
[`CMapAccess::CreateIterator`] hands out, one call, [`CMapIterator::Iterate`], giving each value in turn;
[`CIndexMapIterator`] is the same over an index tree.  This one keeps a [`CMapBlock`]'s own walk
([`CMapBlock::StartIteration`], [`CMapBlock::Iterate`]) and starts it at the first Iterate.

[`CMapMapAccess::CreateIterator`] allocates one and [`CMapMapAccess::FreeIterator`] frees it; a test may also make one
on the stack, Init it over a map and Kill it.  Only TestBaseLib uses it.  It doesn't own the map.

The walk is the map's: through its sorted array and then each of its holding arrays, each in the keys' order.  So it
is in the keys' order only while every key is in one array: no more than 256 put since the map's Init, or none put
since the arrays were last merged ([`CMapBlock::Pack`], [`CMapBlock::Write`], or the fourth holding array filling).
It isn't clear what a walk gives if the map is changed during it.

### [`CMapMapIterator::mpcMap`]

The map walked.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CMapMapIterator::mbStarted`]

Whether Iterate has been called since Init: the first call starts the map's walk, and later ones go on with it.

### [`CMapMapIterator::msIter`]

Where the walk has got to in the map's arrays, which [`CMapBlock::StartIteration`] sets and [`CMapBlock::Iterate`]
moves on.

### [`CMapMapIterator::Init`]

Initialises the iterator over pcMapBlock, not yet started.

### [`CMapMapIterator::Kill`]

Forgets the map, which it leaves as it is.

### [`CMapMapIterator::Iterate`]

Moves to the next key, the first at the first call, and hands back its value.  It copies the key into pvDestKey,
cut to uiMaxKeySize bytes unless that is 0; it adds no terminator.  Past the last key it returns NULL each time, and
leaves the outputs as they were.

- `piDataSize`: gets the value's size, or NULL.  The body calls it puiDataSize.
- `pvDestKey`: gets the key, or NULL to copy none.
- `puiKeySize`: gets the key's whole size, even when the copy was cut, or NULL.
- `uiMaxKeySize`: the most key bytes to copy, 0 for no limit.
- Returns: the value where the map holds it, or NULL when there are no more keys.
