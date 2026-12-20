## [`CValueNamedIndexesConfig`]

A CNamedIndexesConfig that returns the values it was initialised with.  Create allocates and initialises one, and
returns it in a [`CLifeInit`] telling the [`CNamedIndexes`] it is given to to kill and free it.
[`CCodabaseFactory::Create`] makes the Codabase's names' config with it, and TestNamedIndexes its own.

Create with an eviction callback but no orderer asks the strategy for its orderer
([`CIndexTreeEvictionStrategy::GetDataOrderer`]) and passes it on for the tree to keep, without ownership, so a
[`CIndexTreeEvictionStrategyDataOrderer`] and its tree share one order, as they must.  The two other Creates, and
both Inits, take the orderer they are given; the shortest gives none, so a strategy that evicts by an order logs an
error when the tree is made with it.

It keeps the subdirectory's pointer, not a copy, so the name must last as long as the config: the Codabase's and the
tests' are literals or NULL.

### [`CValueNamedIndexesConfig::muiIndexCacheSize`]

The most memory, in bytes, the names tree's nodes may take before it evicts some, which GetIndexCacheSize returns.

### [`CValueNamedIndexesConfig::meWriteThrough`]

Whether the names tree writes each change at once ([`IWT_Yes`]) or at a flush ([`IWT_No`]), which GetWriteThrough
returns.

### [`CValueNamedIndexesConfig::mpEvictionCallback`]

The callback the tree tells of each name it evicts, or NULL, which GetIndexTreeEvictionCallback returns.

### [`CValueNamedIndexesConfig::mszSubDirectory`]

The directory of the names' files under the controller's, or NULL for the controller's own, which GetSubDirectory
returns.  It points at the caller's string.

### [`CValueNamedIndexesConfig::mcEvictionStrategy`]

The eviction strategy and whether its owner is to kill and free it, which GetEvictionStrategy returns.

### [`CValueNamedIndexesConfig::mcIndexTreeDataOrderer`]

The order kept over the names in memory, or a null one, which GetIndexTreeDataOrderer returns.

### [`CValueNamedIndexesConfig::Init`]

Sets each value the getters return.  The shorter one gives no eviction callback and no orderer.

- `szSubDirectory`: the directory of the names' files under the controller's, or NULL; kept, not copied.
- `uiIndexCacheSize`: the most memory, in bytes, the tree's nodes may take.
- `cEvictionStrategy`: the strategy, and whether the tree is to kill and free it.
- `eWriteThrough`: whether the tree writes each change at once.
- `pcEvictionCallback`: the callback the tree tells of each name evicted, or NULL.
- `cIndexTreeDataOrderer`: the order the tree keeps over its names in memory, or a null one.

### [`CValueNamedIndexesConfig::Kill`]

Does nothing but call [`CNamedIndexesConfig::Kill`], which does nothing: the strategy and orderer belong to the
tree once [`CNamedIndexes::Init`] has given them to it.

### [`CValueNamedIndexesConfig::GetIndexCacheSize`]

Returns the cache size Init was given.

### [`CValueNamedIndexesConfig::GetEvictionStrategy`]

Returns the strategy Init was given, with its ownership.

### [`CValueNamedIndexesConfig::GetWriteThrough`]

Returns the write-through Init was given.

### [`CValueNamedIndexesConfig::GetIndexTreeEvictionCallback`]

Returns the eviction callback Init was given, or NULL.

### [`CValueNamedIndexesConfig::GetSubDirectory`]

Returns the subdirectory Init was given.

### [`CValueNamedIndexesConfig::GetIndexTreeDataOrderer`]

Returns the orderer Init was given.

### [`CValueNamedIndexesConfig::Create`]

Allocates a config and initialises it with these values.

- With four arguments: no eviction callback and no orderer.
- With an eviction callback: the orderer is the strategy's own, given without ownership (none for a
  [`CIndexTreeEvictionStrategyRandom`]).  It reads the strategy, so cEvictionStrategy mustn't be null.
- With a callback and an orderer: the orderer as given.  Its szSubDirectory is a `char*`, not a `const char*`
  as the others', so standard C++ won't pass it a string literal.  Nothing calls this form.
- Returns: the config, in a [`CLifeInit`] telling its owner to kill and free it.
