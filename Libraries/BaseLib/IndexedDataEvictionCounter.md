## [`CIndexedDataEvictionCounter`]

Counts the records an indexed data's cache drops from memory.  A test gives one to a [`CIndexedData`] through its
config ([`CValueIndexedDataConfig::Create`]) as its [`CIndexedDataEvictionCallback`], and checks how many records
a run evicted: TestNamedIndexedData's iteration and cache-size tests count the index, data and name evictions so.
A flush calls the callback too, for every record cached, so the count includes those
([`CIndexedDataEvictionCallback`] says when it is called).  It never stops an eviction.

### [`CIndexedDataEvictionCounter::miEvictions`]

How many records it has been told of since Init or Reset.  IndexEvicted adds one and EvictionCount returns it.

### [`CIndexedDataEvictionCounter::Init`]

Initialises the count to zero.

### [`CIndexedDataEvictionCounter::Reset`]

Sets the count back to zero.

### [`CIndexedDataEvictionCounter::IndexEvicted`]

Adds one to the count, ignoring the index and data.

- Returns: true.

### [`CIndexedDataEvictionCounter::EvictionCount`]

How many records it has been told of since Init or Reset.
