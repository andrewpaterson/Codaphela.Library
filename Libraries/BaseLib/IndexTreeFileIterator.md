## [`CIndexTreeFileIterator`]

An iterator over a CIndexTreeFile's keys and their data, for CIndexAccess.  [`CIndexTreeFileAccess::CreateIterator`]
and [`CIndexTreeEvictingAccess::CreateIterator`] make one, so that code written against [`CIndexAccess`] can walk any
tree the same way: call Iterate until it returns false, reading each key and its data with the
[`CIndexTreeIterator`] getters after each true.

It wraps the tree's own iteration, [`CIndexTreeFile::StartIteration`] and [`CIndexTreeFile::Iterate`], keeping its
[`SIndexTreeFileIterator`] (the last key given, which the next step starts from).  Keys come in the order of their
bytes as the tree holds them: a key before the longer keys it starts, and keys that differ by their first different
byte.  A tree that reverses its keys ([`EIndexKeyReverse`]) holds them last byte first, so orders them that way, but
gives each key back in its own order.  The walk reads every node it passes from the tree's files and leaves it in
memory.

The data copied for each key is cut to [`MAX_DATA_SIZE`], the size of the iterator's buffer, while
[`CIndexTreeIterator::GetDataSize`] gives the data's whole size.  The key is kept with a zero after it, so GetKey can
be read as a string.

### [`CIndexTreeFileIterator::sIter`]

The tree's own iterator: the key it last gave and the index to go on from.  Init makes it, Iterate passes it to the
tree, and Kill frees it.  The tree kills it itself when the walk ends.

### [`CIndexTreeFileIterator::mpcTree`]

The tree being walked.  Init sets it and Kill sets it to NULL; it isn't owned.

### [`CIndexTreeFileIterator::Init`]

Initialises the iterator over pcIndexTree, not yet started, with no key and no data.

### [`CIndexTreeFileIterator::Kill`]

Frees the key it holds and the tree's iterator, and forgets the tree.

### [`CIndexTreeFileIterator::Iterate`]

Steps to the next key with data: the first, on the first call.  It copies that key and its data into the iterator,
for the getters to read, or clears them when there are no more keys.

- Returns: false when there are no more keys.
