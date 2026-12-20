## [`CIndexTreeEvictedList`]

Keeps a copy of each key and data an index tree evicts, for a test to check.  A test gives one to a
[`CIndexTreeEvicting`] as its [`CIndexTreeEvictionCallback`] (TestIndexTreeEvicting, TestIndexedData), runs puts and
gets past the cache's size, then reads which keys were evicted, in the order they were, and clears the list for the
next step.  It never stops an eviction.

A key is kept with the zero byte the tree puts after it, so a test can read a text key as a string.

### [`CIndexTreeEvictedList::mcKeys`]

The keys evicted, oldest first, each copied with its ending zero byte.

### [`CIndexTreeEvictedList::mcDatas`]

The data of each key evicted, copied, at the same index as its key in mcKeys.

### [`CIndexTreeEvictedList::Init`]

Initialises both lists empty.

### [`CIndexTreeEvictedList::Kill`]

Frees both lists and the copies in them.

### [`CIndexTreeEvictedList::IndexTreeNodeEvicted`]

Adds a copy of the key and a copy of the data to the end of the lists.

- `pvKey`: the key, which must have a byte after it: iKeySize + 1 bytes are copied.  [`CIndexTreeEvicting`] puts a
  zero there.
- Returns: true, so the node is evicted.

### [`CIndexTreeEvictedList::NumElements`]

How many evictions are on the list.

### [`CIndexTreeEvictedList::GetKey`]

Returns the key evicted at iIndex, 0 being the oldest, with its ending zero.

- `piKeySize`: if not NULL, gets the size kept: the key's length plus one for the zero.

### [`CIndexTreeEvictedList::GetData`]

Returns the data of the key evicted at iIndex.

- `piDataSize`: if not NULL, gets the data's size in bytes.

### [`CIndexTreeEvictedList::Clear`]

Empties both lists, ready for the next step of a test.
