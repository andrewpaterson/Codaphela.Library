## [`CIndexedDataEvictionCallback`]

Told of each record's data as an indexed data's cache drops it from memory.  A [`CIndexedData`] (or a
[`CIndexedMap`]) is given one through its config, and its DescriptorEvicted calls it after the data cache
([`CIndexedFilesEvicting`]) has written a record's data, if it was changed:

- when the cache needs room for another record ([`CIndexedFilesEvicting::CacheDataEvicted`]);
- when the record's descriptor is evicted from the index tree, which takes its data with it
  ([`CIndexedFilesEvicting::Evict`]);
- for every record cached when the cache is flushed ([`CIndexedFilesEvicting::Flush`]), even by a flush that keeps
  the data cached.

[`CIndexedData::DescriptorEvicted`] first forgets the cached copy in the record's descriptor, but only when it has a
callback: without one the descriptor keeps pointing at it.  So giving a callback changes what a flush that keeps the
cache leaves behind (unsettled whether that is meant).

The Codabase gives its indexed data no callback ([`CCodabaseFactory::Create`]); only tests do, with
[`CIndexedDataEvictedList`] or [`CIndexedDataEvictionCounter`].

### [`CIndexedDataEvictionCallback::IndexEvicted`]

Handles a record's data leaving the cache, or being flushed: an implementation is given its index and the data.

- `oi`: the record's index.
- `pvData`: the data as it was cached; the cache can reuse or free it after the call.
- `iDataSize`: the data's size in bytes.
- Returns: false to make [`CIndexedFilesEvicting::Evict`] fail; a cache making room and a flush ignore it.
