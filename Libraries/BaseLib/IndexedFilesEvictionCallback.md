## [`CIndexedFilesEvictionCallback`]

How CIndexedFilesEvicting reads and changes the descriptors its owner keeps.  A record's descriptor
([`CIndexedDataDescriptor`]) says where its bytes are: the file and slot on disk, and the memory in the data cache.
[`CIndexedFilesEvicting`] holds the files and the cache but not the descriptors; its owner keeps those, and
CIndexedFilesEvicting reaches them through this interface whenever it writes a record, moves it on disk, or takes it
out of the cache.

[`CIndexedData`] (descriptors in an evicting tree on disk, [`CIndexedDescriptorsFile`]) and [`CIndexedMap`] (every
descriptor in a map in memory) implement it; each is also a [`CIndexedDataCommon`], which declares the same functions
but DescriptorEvicted.

### [`CIndexedFilesEvictionCallback::DescriptorEvicted`]

Tells the owner that the record at oi has been written out of the cache, its bytes, pvCache, still readable for the
call.  [`CIndexedFilesEvicting::Evict`] and [`CIndexedFilesEvicting::CacheDataEvicted`] call it after the record is
written and its descriptor no longer points at the cache.  [`CIndexedFilesEvicting::Flush`] calls it for every record
as it empties the cache.  [`CIndexedData::DescriptorEvicted`] and [`CIndexedMap::DescriptorEvicted`] pass it on to
the user's [`CIndexedDataEvictionCallback`].

- Returns: false if the owner failed.

### [`CIndexedFilesEvictionCallback::GetDescriptor`]

Copies the descriptor of oi into pcDescriptor.

- `bNoEviction`: true to find it without letting the owner's descriptor tree evict anything to make room.
  [`CIndexedFilesEvicting`] passes true in Flush, Evict and SetCacheData, and false when the cache evicts a record to
  make room (CacheDataEvicted).
- Returns: false if oi has no descriptor.

### [`CIndexedFilesEvictionCallback::SetDescriptor`]

Sets the descriptor of oi to pcDescriptor, adding it if oi has none.

- `bNoEviction`: as GetDescriptor's.
- Returns: false if it couldn't be set.

### [`CIndexedFilesEvictionCallback::UpdateDescriptorCache`]

Sets where the descriptor of oi says the record is in the cache, and its size there; NULL and 0 say it isn't cached.
It changes only a descriptor in memory.

- Returns: false if oi's descriptor isn't in memory.
