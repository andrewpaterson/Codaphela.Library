## [`CIndexedCacheResult`]

The cache memory CIndexedCache::Allocate gave a record, or none if it failed.  [`CIndexedCache::Allocate`] returns
one, and [`CIndexedFilesEvicting`] reads it when it puts a record into its data cache: when it reads a record from
its file ([`CIndexedFilesEvicting::GetData`]) and when it caches one being written
([`CIndexedFilesEvicting::SetCacheData`]).  A result that failed holds NULL, so IsCached and GetCache say the same
thing two ways.

### [`CIndexedCacheResult::mpvCache`]

The memory the cache gave, where the record's bytes go, or NULL if it gave none.  Fail and Succeed set it; IsCached
and GetCache read it.

### [`CIndexedCacheResult::Fail`]

Sets the result to failed: no memory.

### [`CIndexedCacheResult::Succeed`]

Sets the result to the memory the cache gave.

### [`CIndexedCacheResult::IsCached`]

Whether the cache gave memory.

### [`CIndexedCacheResult::GetCache`]

Returns the memory the cache gave, or NULL if it gave none.
