## [`CIndexTreeIterator`]

An iterator over an index tree's keys and their data, for CIndexAccess.  [`CIndexAccess::CreateIterator`] returns
one, so that code written against [`CIndexAccess`] can walk any tree the same way: call Iterate until it returns
false, reading each key and its data with the getters after each true, then give the iterator back to FreeIterator.
[`CIndexTreeFileIterator`] walks a tree on disk ([`CIndexTreeFileAccess`], [`CIndexTreeEvictingAccess`]), and
[`CIndexTreeMemoryIterator`] one in memory ([`CIndexTreeMemoryAccess`]).  Only TestBaseLib's tests iterate through
them (TestIndexTreeAccess, TestIndexTreeIterator, TestIndexTreeFileIterator).

This class holds what each step gives, which the derived Iterate fills in through the tree's own iteration: a copy
of the key, with a zero after it so that GetKey can be read as a string, and a copy of the data, cut to
[`MAX_DATA_SIZE`] (8 KB), with their sizes.  The data buffer is inside the object, so an iterator is over 8 KB (8280
bytes in a 64 bit build, 8240 in a 32 bit one, measured with g++): the accesses allocate it on the heap.  The key
starts in the object, [`INDEX_TREE_ITERATOR_KEY_SIZE`] bytes, and a longer one grows onto the heap, which Kill frees.

### [`CIndexTreeIterator::macKey`]

The key Iterate last gave, with a zero after it.  Empty before the first Iterate and after the last.

### [`CIndexTreeIterator::macData`]

The data Iterate last gave, up to [`MAX_DATA_SIZE`] bytes.  Zeroed before the first Iterate and after the last.

### [`CIndexTreeIterator::muiType`]

Which kind of iterator it is: [`INDEX_TREE_FILE_ITERATOR_TYPE`] or [`INDEX_TREE_MEMORY_ITERATOR_TYPE`], as the
derived Init gives it.  Nothing reads it.

### [`CIndexTreeIterator::mbStarted`]

Whether Iterate has run: the derived Iterate starts the tree's iteration the first time and steps it after.

### [`CIndexTreeIterator::miKeySize`]

The length of the key Iterate last gave, without the zero; 0 before the first Iterate and after the last.

### [`CIndexTreeIterator::miDataSize`]

The whole size of the data Iterate last gave; 0 before the first Iterate and after the last.

### [`CIndexTreeIterator::Init`]

Initialises the iterator, not yet started, with no key and no data.

- `uiType`: which kind of iterator it is (muiType).

### [`CIndexTreeIterator::Kill`]

Clears the key and data and frees a key that grew onto the heap.  The derived Kill frees the tree's iterator first.

### [`CIndexTreeIterator::GetDataSize`]

Returns the whole size of the data Iterate last gave.

### [`CIndexTreeIterator::GetData`]

Returns the data Iterate last gave, as many bytes as GetDataSize says.  Nothing calls it yet.

### [`CIndexTreeIterator::GetKeySize`]

Returns the length of the key Iterate last gave, without the zero after it.  Nothing calls it yet.

### [`CIndexTreeIterator::GetKey`]

Returns the key Iterate last gave, with a zero after it.  It is to be read only after Iterate returned true.

### [`CIndexTreeIterator::Iterate`]

Steps to the next key with data: the first, on the first call.  It is pure virtual: each derived class walks its own
kind of tree.

- Returns: false when there are no more keys.

### [`CIndexTreeIterator::Clear`]

Empties the key, zeroes the whole data buffer and sets both sizes to 0.  It empties the key only while the key's
array is initialised, so a second Kill leaves the freed key alone.

### [`CIndexTreeIterator::SetKey`]

Copies uiKeySize bytes from puiKey into the iterator's key, with a zero after them, growing the key onto the heap if
it is longer than the object holds.
