## [`CIndexTreeEvictionCounter`]

Counts the keys with data an evicting index tree drops from memory.  A test gives one to a [`CIndexTreeEvicting`]
as its [`CIndexTreeEvictionCallback`], through a config (TestNamedIndexes, TestNamedIndexedData), then checks how
many evictions a run of puts and gets caused.  It never stops an eviction.

### [`CIndexTreeEvictionCounter::miEvictions`]

How many evictions it has been told of since Init or Reset.  IndexTreeNodeEvicted adds one and EvictionCount
returns it.

### [`CIndexTreeEvictionCounter::Init`]

Initialises the count to zero.

### [`CIndexTreeEvictionCounter::Reset`]

Sets the count back to zero.

### [`CIndexTreeEvictionCounter::IndexTreeNodeEvicted`]

Adds one to the count, ignoring the key and data.

- Returns: true, so the node is evicted.

### [`CIndexTreeEvictionCounter::EvictionCount`]

How many evictions it has been told of since Init or Reset.
