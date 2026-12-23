## [`CMemoryCacheEvictedData`]

An eviction callback that keeps a copy of every element its cache evicts.  It is given to [`CMemoryCache::Init`],
and each time the cache evicts an element it adds the element's bytes to a list ([`CListVariable`]) before they are
overwritten.  Only TestMemoryCache uses it, to check what was evicted and in which order.

### [`CMemoryCacheEvictedData::mcEvictedData`]

The copies, in the order the elements were evicted.

### [`CMemoryCacheEvictedData::Init`]

Initialises the list of copies, empty.

### [`CMemoryCacheEvictedData::Kill`]

Frees the copies.

### [`CMemoryCacheEvictedData::CacheDataEvicted`]

Adds a copy of the evicted element's bytes, of the size its descriptor gives, to the end of the list.

- Returns: false if the list returned no copy.

### [`CMemoryCacheEvictedData::NumElements`]

How many evicted elements have been copied.

### [`CMemoryCacheEvictedData::Get`]

Returns the copy of the evicted element at iIndex, 0 being the first evicted.

- `puiDataSize`: if not NULL, set to the copy's size in bytes.
