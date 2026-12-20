## [`CIndexedDataEvictedList`]

Keeps a copy of each record an indexed data's cache evicts, for a test to check.  A test gives one to a
[`CIndexedData`] through its config as its [`CIndexedDataEvictionCallback`] (TestIndexedData), puts records past the
data cache's size, then reads which indexes were evicted, in the order they were, and what their data was.  It never
stops an eviction.  A flush calls it too, for every record cached ([`CIndexedDataEvictionCallback`] says when).

### [`CIndexedDataEvictedList::mcKeys`]

The indexes of the records evicted, oldest first.

### [`CIndexedDataEvictedList::mcDatas`]

The data of each record evicted, copied, at the same index as its key in mcKeys.

### [`CIndexedDataEvictedList::Init`]

Initialises both lists empty.

### [`CIndexedDataEvictedList::Kill`]

Frees both lists and the copies in them.

### [`CIndexedDataEvictedList::IndexEvicted`]

Adds the record's index and a copy of its data to the end of the lists.

- Returns: true.

### [`CIndexedDataEvictedList::NumElements`]

How many evictions are on the list.

### [`CIndexedDataEvictedList::GetKey`]

Returns the index of the record evicted at iIndex, 0 being the oldest.

### [`CIndexedDataEvictedList::GetData`]

Returns the data of the record evicted at iIndex.

- `piDataSize`: if not NULL, gets the data's size in bytes.

### [`CIndexedDataEvictedList::Clear`]

Empties both lists, ready for the next step of a test.
