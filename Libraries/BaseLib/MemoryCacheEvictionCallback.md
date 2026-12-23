## [`CMemoryCacheEvictionCallback`]

What a memory cache calls with each element it is about to evict.  A class that needs to know derives from it and
gives itself to [`CMemoryCache::Init`].  [`CIndexedFilesEvicting`] does, to write a changed record to its file
before the cache reuses its bytes; [`CMemoryCacheEvictedData`] keeps a copy of each for tests.

### [`CMemoryCacheEvictionCallback::CacheDataEvicted`]

Called by [`CMemoryCache::Allocate`] for each element the new one will lie over, oldest first, before any of them
is overwritten.  The element's bytes and descriptor are still whole during the call and aren't afterwards, so what
is needed must be copied or written out now.  It isn't called by [`CMemoryCache::Deallocate`],
[`CMemoryCache::Clear`] or [`CMemoryCache::Kill`].

- `pvData`: the evicted element's bytes.
- `psDescriptor`: its descriptor, which gives its size; it is the user's own larger descriptor if the cache was
  given one.
- Returns: whether the element may go.  False keeps it, and [`CMemoryCache::Allocate`] then returns NULL.
