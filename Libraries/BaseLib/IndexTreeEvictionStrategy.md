## [`CIndexTreeEvictionStrategy`]

Chooses the node an evicting index tree drops from memory next.  A [`CIndexTreeEvicting`] is given one when it is
initialised, calls SetIndexTree with itself, and from then on, each time a touch of a key leaves its nodes taking
more memory than its cutoff, calls Run until enough is freed ([`CIndexTreeEvicting::PotentiallyEvict`]).  Run evicts
one node, never the one just touched.

There are two:

- [`CIndexTreeEvictionStrategyRandom`] walks from the root to a node in memory with no children in memory, choosing
  each child at random.
- [`CIndexTreeEvictionStrategyDataOrderer`] evicts the data last in the tree's data orderer, such as the least
  recently used.

[`CIndexTreeEvictionStrategyFactory`] makes one by type.  A strategy belongs to one tree: SetIndexTree logs an error
if it is given a second.

### [`CIndexTreeEvictionStrategy::mpcIndexTree`]

The tree whose nodes it evicts, which SetIndexTree sets and Init and the subclasses' Kill set to NULL.

### [`CIndexTreeEvictionStrategy::Init`]

Initialises it with no tree, for a subclass's Init to call.

### [`CIndexTreeEvictionStrategy::SetIndexTree`]

Sets the tree whose nodes it evicts.  [`CIndexTreeEvicting::Init`] calls it with itself.

- `pcIndexTree`: the tree; if it already has one and this isn't NULL, it logs an error and takes the new one all
  the same.

### [`CIndexTreeEvictionStrategy::Run`]

Evicts one node chosen by the strategy, through EvictNode.

- `pcDontEvict`: the node of the key just touched, which mustn't be evicted, or NULL.
- Returns: false if it found nothing it could evict.

### [`CIndexTreeEvictionStrategy::GetDataOrderer`]

Returns the data orderer the strategy evicts by, or NULL: NULL here, and
[`CIndexTreeEvictionStrategyDataOrderer::GetDataOrderer`] returns its own.  [`CValueNamedIndexesConfig::Create`]
gives it to the tree, which must keep its data in the same order.

### [`CIndexTreeEvictionStrategy::EvictNode`]

Evicts pcNode from the tree's memory, with [`CIndexTreeEvicting::EvictNode`]: the tree's eviction callback is told,
and the node is written if it was changed and freed.

- Returns: false if the callback refused or the node couldn't be evicted.

### [`CIndexTreeEvictionStrategy::GetRootNode`]

Returns the tree's root node, which is always in memory.
