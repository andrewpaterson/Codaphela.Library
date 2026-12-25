## [`CIndexedDataEvictionCallback`]

Told of each record's data as an indexed data's cache drops it from memory.  A [`CIndexedData`] is given one through
its config and a [`CIndexedMap`] through its Init, and the owner's DescriptorEvicted calls it after the data cache
([`CIndexedFilesEvicting`]) has written a record's data, if it was changed:

- when the cache needs room for another record ([`CIndexedFilesEvicting::CacheDataEvicted`]);
- when the record's descriptor is evicted from the index tree, which takes its data with it
  ([`CIndexedFilesEvicting::Evict`]);
- for every record cached when a flush empties the cache ([`CIndexedFilesEvicting::Flush`]).

The Codabase gives its indexed data no callback ([`CCodabaseFactory::Create`]); only tests do, with
[`CIndexedDataEvictedList`] or [`CIndexedDataEvictionCounter`].

### [`CIndexedDataEvictionCallback::IndexEvicted`]

Handles a record's data leaving the cache: an implementation is given its index and the data.

- `oi`: the record's index.
- `pvData`: the data as it was cached; the cache can reuse or free it after the call.
- `iDataSize`: the data's size in bytes.
- Returns: false to make [`CIndexedFilesEvicting::Evict`] fail; a cache making room and a flush ignore it.
