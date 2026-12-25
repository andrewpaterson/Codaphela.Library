## [`CIndexTreeEvictionStrategyDataOrderer`]

Evicts the data last in the tree's data orderer: the oldest by its order.  A [`CIndexTreeDataOrderer`] keeps a list
of the tree's data in memory, newest first, and moves an entry to the front as its kind says: on each put, get and
key check for a [`CAccessDataOrderer`] (so the last is the least recently used), on each put for a
[`CModificationDataOrderer`], and never for a [`CCreationDataOrderer`] (so the last is the first still in memory).
Run evicts the node whose data is last.

The orderer must be the tree's own: the tree tells it of each put, get and removal, and the strategy only reads it.
So the same orderer is given to both: for the Codabase's names and index, [`CValueNamedIndexesConfig::Create`] and
[`CValueIndexedDataConfig::Create`] give the tree the strategy's, without ownership, and the compiler's
[`CIndexTreeSpillStore`] gives both a local one.  SetIndexTree logs an error if the tree has another or none.

Only nodes with data are on the list, so Run evicts a node without data only as part of evicting one below it
([`CIndexTreeFile::EvictNode`] frees the parents left with nothing in memory).  [`CIndexTreeEvicting`] frees the others
itself, after a look-up that finds nothing and when the strategy has nothing left to evict.

### [`CIndexTreeEvictionStrategyDataOrderer::mcLifeOrderer`]

Whether the strategy kills and frees the orderer when it is killed, as the [`CLifeInit`] given to Init said.

### [`CIndexTreeEvictionStrategyDataOrderer::mpcOrderer`]

The orderer Run reads, set by Init.

### [`CIndexTreeEvictionStrategyDataOrderer::Init`]

Initialises it with no tree, taking the orderer it evicts by.

- `cOrderer`: the orderer, and whether the strategy is to kill and free it.

### [`CIndexTreeEvictionStrategyDataOrderer::Kill`]

Kills and frees the orderer if Init was told to, and forgets the tree.  [`CIndexTreeEvicting::Kill`] kills its
strategy before its tree, so an orderer the strategy owns is gone while the tree is killed (unsettled whether the
tree's Kill still touches it).

### [`CIndexTreeEvictionStrategyDataOrderer::SetIndexTree`]

Sets the tree whose nodes it evicts, as [`CIndexTreeEvictionStrategy::SetIndexTree`] does, then checks that the
tree's data orderer is this strategy's, logging an error if it isn't.  The tree is kept either way.

### [`CIndexTreeEvictionStrategyDataOrderer::Run`]

Evicts the node whose data is last in the orderer, with EvictNode.

- `pcDontEvict`: the node of the key just touched.  If it is the last, Run evicts nothing, even though others are
  in memory.
- Returns: false if the last is pcDontEvict, the orderer is empty, or the eviction failed.

### [`CIndexTreeEvictionStrategyDataOrderer::GetDataOrderer`]

Returns the orderer it evicts by, so that a config can give the same one to the tree.
