## [`CNamedIndexesConfig`]

What a [`CNamedIndexes`] is made with: its directory, cache and eviction.  [`CNamedIndexes::Init`] takes one in a
[`CLifeInit`], reads each of these once to initialise its [`CIndexTreeEvicting`], and keeps the config until it is
killed.  [`CValueNamedIndexesConfig`] is the only one: it returns the values it was given.
[`CCodabaseFactory::Create`] makes the Codabase's: "Names", the names cache's size, an [`ITESST_Access`] strategy and
the store's write-through.

The strategy and the orderer come as [`CLifeInit`]s, so each says whether the tree is to kill and free it.  The tree
takes them over when it is initialised; the config doesn't own them.

### [`CNamedIndexesConfig::Kill`]

Does nothing here; [`CNamedIndexes::Kill`] kills its config after its tree.

### [`CNamedIndexesConfig::GetIndexCacheSize`]

Returns the most memory, in bytes, the names tree's nodes may take before it evicts some (the tree's cutoff,
compared with [`CIndexTreeEvicting::GetSystemMemorySize`]).

### [`CNamedIndexesConfig::GetEvictionStrategy`]

Returns the strategy that chooses which names leave memory, with whether the tree is to kill and free it.

### [`CNamedIndexesConfig::GetWriteThrough`]

Returns whether each change is written to the files at once ([`IWT_Yes`]) or kept in memory until a flush
([`IWT_No`]).

### [`CNamedIndexesConfig::GetIndexTreeEvictionCallback`]

Returns the callback told of each name evicted from memory, or NULL.  The tree calls it, not [`CNamedIndexes`].

### [`CNamedIndexesConfig::GetSubDirectory`]

Returns the directory, under the durable file controller's, that holds the names' files; NULL for the controller's
own.

### [`CNamedIndexesConfig::GetIndexTreeDataOrderer`]

Returns the order kept over the names in memory, or a null one for none.  A strategy that evicts by an order
([`CIndexTreeEvictionStrategyDataOrderer`]) needs the tree to keep the same one.
