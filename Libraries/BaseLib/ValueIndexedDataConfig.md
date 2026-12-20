## [`CValueIndexedDataConfig`]

A CIndexedDataConfig that holds the values it is given and returns them.  [`CCodabaseFactory::Create`] and the tests
make one with Create and hand it to [`CIndexedData::Init`], which kills and frees it when the indexed data is killed.

It keeps the subdirectory as the pointer it was given, not a copy: the string must last as long as the config does.
Only [`CIndexedData::Init`] reads it, so in practice it must last until then.

Kill doesn't kill the eviction strategy or the data orderer it holds: GetEvictionStrategy and GetIndexTreeDataOrderer
hand them on, and the descriptor tree that receives them decides, by each CLifeInit's flags, whether it kills them.

### [`CValueIndexedDataConfig::muiDataCacheSize`]

The size in bytes of the cache of records in memory, 0 for none.  Init sets it; GetDataCacheSize returns it.

### [`CValueIndexedDataConfig::muiIndexCacheSize`]

The size in bytes the descriptor tree may use in memory.  Init sets it; GetIndexCacheSize returns it.

### [`CValueIndexedDataConfig::meWriteThrough`]

Whether changes are written to the files at once.  Init sets it; GetWriteThrough returns it.

### [`CValueIndexedDataConfig::mpcIndexTreeEvictionUserCallback`]

The callback told when the descriptor tree evicts a descriptor, or NULL.  Init sets it;
GetIndexTreeEvictionUserCallback returns it.

### [`CValueIndexedDataConfig::mpcIndexedDataEvictionUserCallback`]

The callback told when a record leaves the data cache, or NULL.  Init sets it; GetIndexedDataEvictionUserCallback
returns it.

### [`CValueIndexedDataConfig::mszSubDirectory`]

The subdirectory the files go in, or NULL for none: the caller's string, not a copy.  Init sets it; GetSubdirectory
returns it.

### [`CValueIndexedDataConfig::mcEvictionStrategy`]

The strategy that chooses which descriptors the tree evicts.  Init sets it; GetEvictionStrategy returns a copy.

### [`CValueIndexedDataConfig::mcIndexTreeDataOrderer`]

The orderer for the descriptor tree's nodes, or a null CLifeInit.  Init sets it; GetIndexTreeDataOrderer returns a
copy.

### [`CValueIndexedDataConfig::Init`]

Initialises the config with the values given.  The shorter overload gives no callbacks and no data orderer.

- `szSubDirectory`: kept as given, not copied.

### [`CValueIndexedDataConfig::Kill`]

Kills the config through [`CIndexedDataConfig::Kill`], which does nothing.  It leaves the strategy and the orderer
alone.

### [`CValueIndexedDataConfig::GetSubdirectory`]

Returns the subdirectory Init was given.

### [`CValueIndexedDataConfig::GetDataCacheSize`]

Returns the data cache's size Init was given.

### [`CValueIndexedDataConfig::GetIndexCacheSize`]

Returns the descriptor tree's cache size Init was given.

### [`CValueIndexedDataConfig::GetWriteThrough`]

Returns the write-through mode Init was given.

### [`CValueIndexedDataConfig::GetIndexTreeEvictionUserCallback`]

Returns the descriptor tree's eviction callback Init was given, or NULL.

### [`CValueIndexedDataConfig::GetIndexedDataEvictionUserCallback`]

Returns the data cache's eviction callback Init was given, or NULL.

### [`CValueIndexedDataConfig::GetEvictionStrategy`]

Returns a copy of the eviction strategy's CLifeInit Init was given.

### [`CValueIndexedDataConfig::GetIndexTreeDataOrderer`]

Returns a copy of the data orderer's CLifeInit Init was given.

### [`CValueIndexedDataConfig::Create`]

Allocates a config, initialises it with the values given and returns it as a CLifeInit that says to kill and free
it.  The three overloads differ in the data orderer:

- The shortest gives no callbacks and no data orderer.  A strategy that evicts by a data orderer
  ([`CIndexTreeEvictionStrategyDataOrderer`]) then logs an error when it is given the tree.
- The one with the two callbacks takes the data orderer from the strategy
  ([`CIndexTreeEvictionStrategy::GetDataOrderer`], NULL unless the strategy evicts by one) and hands it on without its
  ownership.  [`CCodabaseFactory::Create`] uses it.
- The longest takes the data orderer as given.  Its subdirectory is a `char*`, not a `const char*`.
