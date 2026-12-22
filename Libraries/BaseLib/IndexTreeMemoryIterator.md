## [`CIndexTreeMemoryIterator`]

An iterator over a CIndexTreeMemory's keys and their data, for CIndexAccess.
[`CIndexTreeMemoryAccess::CreateIterator`] makes one, so that code written against [`CIndexAccess`] can walk a tree
in memory as it walks one on disk ([`CIndexTreeFileIterator`]): call Iterate until it returns false, reading each key
and its data with the [`CIndexTreeIterator`] getters after each true.

It wraps the tree's own iteration, [`CIndexTreeMemory::StartIteration`] and [`CIndexTreeMemory::Iterate`], keeping
its [`SIndexTreeMemoryIterator`]: the last key given and the slot to go on from.  Each step finds that key's node
again from the key, then walks on from it, so nodes may move in memory between steps.  If the last key given has
been removed and its node freed, the walk ends there.  Keys come in the order of their bytes as the tree holds them:
a key before the longer keys it starts, and keys that differ by their first different byte.  A tree that reverses
its keys ([`EIndexKeyReverse`]) holds them last byte first, so orders them that way, but gives each key back in its
own order.

Each step counts as reading the key's data for the tree's data orderer ([`CIndexTree::GetReorderData`]): with a
[`CAccessDataOrderer`], walking the tree moves each key to the front of the order in turn.  The data copied for each
key is cut to [`MAX_DATA_SIZE`], the size of the iterator's buffer, which a tree's data never exceeds.

### [`CIndexTreeMemoryIterator::sIter`]

The tree's own iterator: the key it last gave and the slot to go on from.  Init makes it, Iterate passes it to the
tree, and Kill frees it.  The tree frees it itself when the walk ends.

### [`CIndexTreeMemoryIterator::mpcTree`]

The tree being walked.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexTreeMemoryIterator::Init`]

Initialises the iterator over pcIndexTree, not yet started, with no key and no data.

### [`CIndexTreeMemoryIterator::Kill`]

Frees the key it holds and the tree's iterator, and forgets the tree.

### [`CIndexTreeMemoryIterator::Iterate`]

Steps to the next key with data: the first, on the first call.  It copies that key and its data into the iterator,
for the getters to read, or clears them when there are no more keys.

- Returns: false when there are no more keys.
