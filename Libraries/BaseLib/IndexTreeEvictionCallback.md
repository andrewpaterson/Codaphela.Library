## [`CIndexTreeEvictionCallback`]

Told of each key and its data as an evicting index tree drops them from memory.  A [`CIndexTreeEvicting`] is given
one when it is initialised, and calls it from [`CIndexTreeEvicting::EvictNodeWithObject`] for each node with data it
is about to evict, whether its eviction strategy chose the node or [`CIndexTreeEvicting::Evict`] was asked for its
key.  A node without data is evicted without a call.

The callback can stop the eviction: returning false leaves the node in memory.  It is told before the tree writes
the node (when it isn't write-through) and frees it, so it can still be told of a node that then fails to go, such as
one whose children are still in memory ([`CIndexTreeFile::CanEvict`]).

What implements it:

- [`CIndexedDescriptorsFile`]: the Codabase's tree from [`OIndex`] to descriptor, which evicts the record's data from
  the data cache with its descriptor ([`CIndexedData::EvictData`]).
- [`CIndexTreeEvictionCallbackWrapper`]: calls two callbacks, so a test's callback can be told as well as
  CIndexedDescriptorsFile.
- [`CNamedIndexes`]: only checks that the data is an [`OIndex`]; [`CNamedIndexes::Init`] doesn't give it to its own
  tree, so it is called only if its config names it.
- [`CIndexTreeEvictedList`] and [`CIndexTreeEvictionCounter`], for tests.

### [`CIndexTreeEvictionCallback::IndexTreeNodeEvicted`]

Handles a node about to be evicted: an implementation is given the node's key and data, and says whether it may go.

- `pvKey`: the key, as it was put (not reversed), followed by a zero byte that isn't counted in iKeySize.  It is a
  copy the evicting tree frees after the call.
- `iKeySize`: the key's length in bytes.
- `pvData`: the node's data, in the tree's own memory, freed when the node is evicted.
- `iDataSize`: the data's size in bytes.
- Returns: false to keep the node in memory.
