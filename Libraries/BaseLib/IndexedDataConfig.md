## [`CIndexedDataConfig`]

The settings a CIndexedData is made with: directory, caches and eviction.  [`CIndexedData::Init`] is given one as a
[`CLifeInit`], takes charge of it (it kills and frees it in [`CIndexedData::Kill`] if the CLifeInit says to), and
reads every getter once, in Init, to set up its descriptor tree ([`CIndexedDescriptorsFile`]) and its data files
([`CIndexedFilesEvicting`]).  Nothing reads the settings again after Init.

The getters are pure: [`CValueIndexedDataConfig`] is the one class that gives them, from values it is handed, and
[`CValueIndexedDataConfig::Create`] is how the Codabase ([`CCodabaseFactory::Create`]) and the tests make one.  It
declares CIndexedData a friend; nothing in the class is private, so what the friendship is for isn't settled by the
code.

### [`CIndexedDataConfig::Kill`]

Does nothing: the class holds nothing.  [`CValueIndexedDataConfig::Kill`] calls it.

### [`CIndexedDataConfig::GetSubdirectory`]

Returns the directory, inside the durable file controller's directories, that the descriptor tree's files and the
data files are kept in, or NULL to keep them in the controller's directories themselves.  The Codabase's is "Index".

### [`CIndexedDataConfig::GetDataCacheSize`]

Returns the size in bytes of the cache of records in memory ([`CIndexedFilesEvicting`]'s); 0 for no cache, every
record then read from and written to its file each time.

### [`CIndexedDataConfig::GetIndexCacheSize`]

Returns the size in bytes the descriptor tree may use in memory before it evicts nodes ([`CIndexTreeEvicting`]).

### [`CIndexedDataConfig::GetWriteThrough`]

Returns whether a change is written to the files at once ([`IWT_Yes`]) or kept in the caches until a flush or an
eviction writes it ([`IWT_No`]).

### [`CIndexedDataConfig::GetIndexTreeEvictionUserCallback`]

Returns the callback the descriptor tree tells, before CIndexedData's own handling, when it evicts a descriptor, or
NULL for none ([`CIndexedDescriptorsFile::Init`] wraps the two).

### [`CIndexedDataConfig::GetIndexedDataEvictionUserCallback`]

Returns the callback told when a record leaves the data cache ([`CIndexedData::DescriptorEvicted`] calls its
IndexEvicted), or NULL for none.

### [`CIndexedDataConfig::GetEvictionStrategy`]

Returns the strategy that chooses which descriptors the tree evicts when its cache is full, handed on to
[`CIndexTreeEvicting`] as a CLifeInit.

### [`CIndexedDataConfig::GetIndexTreeDataOrderer`]

Returns the orderer that keeps the descriptor tree's nodes in an order (by access, for one), handed on to the tree,
or a null CLifeInit for none.  A strategy that evicts by that order needs it
([`CIndexTreeEvictionStrategyDataOrderer`] logs an error when its tree has none).
