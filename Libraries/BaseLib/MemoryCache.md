## [`CMemoryCache`]

A fixed-size cache of elements that evicts its oldest to make room for new ones.  It allocates one block and keeps a
[`CCircularMemoryList`] in it: Allocate puts each new element straight after the newest, and goes back to the
block's start when the element doesn't fit before the block's end.  The older elements in its way are evicted, oldest
first: those it lies over and, when it goes back to the start, any between the oldest and the block's end.  So elements
leave in the order they were allocated, not by how lately they were used, and the bytes left over at the block's end
each time round aren't used.

[`CIndexedCache`] holds one for the records [`CIndexedFilesEvicting`] caches, and is its only user outside tests:

- Init allocates the block and takes the eviction callback and the size of the descriptor before each element.
- Allocate returns an element's bytes for the caller to fill.  Before it overwrites an evicted element it calls the
  callback with that element's bytes and descriptor ([`CMemoryCacheEvictionCallback::CacheDataEvicted`]), which is
  where [`CIndexedFilesEvicting`] writes a changed record to its file.
- Deallocate takes one element out and Clear all of them, neither calling the callback.
- Kill frees the block, without calling the callback for what is still in it.

An element's pointer is good until the element is evicted or the cache is resized.  The cache doesn't tell an
element's holder otherwise than through the callback.

If the block can't be allocated, Init logs an error and the cache holds nothing: its size is 0 and every Allocate
returns NULL.

### [`CMemoryCache::mpcEvictionCallback`]

What Allocate calls for each element it evicts, or NULL for none.  Init sets it; the cache doesn't own it.

### [`CMemoryCache::mcMemoryList`]

The list of elements kept in the block.

### [`CMemoryCache::mpvCache`]

The block: the list's header ([`SCircularMemoryList`]) and then the elements.  Init allocates it with
`#!text malloc`, Resize reallocates it and Kill frees it.

### [`CMemoryCache::Init`]

Allocates the block and initialises the list in it, empty.  If there is no memory for the block it logs an error, and
the cache has a size of 0.

- `uiCacheSize`: the bytes for elements, each of which takes its descriptor's size as well as its own.
- `pcEvictionCallback`: called for each element evicted; NULL for none.
- `iDescriptorSize`: the bytes before each element's own; a user's larger descriptor must start with an
  [`SMemoryCacheDescriptor`].
- `bZeroMemory`: whether to fill the elements' bytes with zeros.

### [`CMemoryCache::Kill`]

Frees the block and sets the list's pointers to NULL.

### [`CMemoryCache::Resize`]

Reallocates the block for uiNewCacheSize bytes of elements and points the list at it
([`CCircularMemoryList::Remap`]), which moves elements at the block's start up into the new room if the list had
gone round.  The block may move, so every element pointer held from before is stale; only tests call it.  It is for
growing: nothing evicts or checks the elements that a smaller size cuts off.  If the block can't be reallocated it
logs an error and leaves the cache as it was.

### [`CMemoryCache::Allocate`]

Makes room for an element of uiDataSize bytes and returns its bytes.  It calls PreAllocate to choose the place and
find the elements in the way, calls the eviction callback for each of those, oldest first, while their bytes are still
whole, then calls PostAllocate to link the new element in.  If the callback refuses one, that element and those after
it stay in the cache, those before it are taken out, and there is no room for the new one.  The new element's bytes
hold whatever was there before.

- Returns: the element's bytes; NULL if the element and its descriptor are larger than the whole cache, there is no
  memory for the list of what to evict, or the callback refused an eviction.

### [`CMemoryCache::GetSize`]

Returns how many bytes the element at pvData has.

### [`CMemoryCache::StartIteration`]

Returns the oldest element's bytes, or NULL if the cache is empty, to start a walk that Iterate continues.

### [`CMemoryCache::Iterate`]

Returns the bytes of the element allocated after pvCurrent, or NULL when pvCurrent is the newest.

### [`CMemoryCache::GetFirst`]

Returns the oldest element's bytes, or NULL if the cache is empty.

### [`CMemoryCache::GetLast`]

Returns the newest element's bytes, or NULL if the cache is empty.

### [`CMemoryCache::GetNext`]

Returns the bytes of the element allocated after pvCurrent; after the newest it returns the oldest
([`CCircularMemoryList::GetNext`]).

### [`CMemoryCache::GetPrev`]

Returns the bytes of the element allocated before pvCurrent; before the oldest it returns the newest.

### [`CMemoryCache::Clear`]

Empties the cache without calling the eviction callback.  The block's bytes are zeroed only if bZeroMemory.

### [`CMemoryCache::Deallocate`]

Takes the element at pvCache out of the cache without calling the eviction callback; NULL is ignored.  Its bytes
become a gap that is used again only when allocation comes round to it
([`CCircularMemoryList::Deallocate`]).  [`CIndexedCache::Invalidate`] calls it.

### [`CMemoryCache::NumElements`]

How many elements the cache holds, counted by walking them; NumElements(iSize) counts those of exactly iSize bytes.

### [`CMemoryCache::GetDescriptorSize`]

Returns the bytes before each element's own, as Init was given.

### [`CMemoryCache::GetCacheSize`]

Returns the bytes the cache has for elements and their descriptors.

### [`CMemoryCache::GetCache`]

Returns the block's start, which is the list's header and not the first element.  Tests take element offsets from
it across a Resize.

### [`CMemoryCache::GetAllocatedSize`]

Returns the bytes the elements take, descriptors included, added up by walking them.

### [`CMemoryCache::CanCache`]

Whether an element of uiDataSize bytes could be allocated at all: it and its descriptor are no larger than the
cache.

### [`CMemoryCache::ValidateCache`]

Checks the list's links and sizes ([`CCircularMemoryList::ValidateCache`]).

- Returns: false if a fault was found, which is also logged.

### [`CMemoryCache::Dump`]

Prints every element ([`CCircularMemoryList::Dump`]).

### [`CMemoryCache::PreAllocate`]

Chooses where a new element goes and lists what is in its way, changing nothing in the cache.  The place is
straight after the newest element if the element and its descriptor fit between there and the block's end, and the
block's start otherwise or when the cache is empty.  It fills pcPreAllocationResult with the place, the size with
the descriptor, and the elements in the way ([`CCircularMemoryList::FindOverlapping`]).

- `pcPreAllocationResult`: initialised with the element's size; filled in.
- Returns: false if the element and its descriptor are larger than the whole cache, or, logging an error, if there is
  no memory for the list of what is in the way: one left out would be written over without being evicted.

### [`CMemoryCache::PostAllocate`]

Links the new element in at the place PreAllocate chose and sets its size.  With nothing in the way it is added
after the newest ([`CCircularMemoryList::InsertNext`]).  If the elements in the way reach the newest, every element
is going and the new one becomes the only element, at the block's start
([`CCircularMemoryList::OneAllocation`]).  Otherwise the evicted elements are unlinked and the new one made the
newest ([`CCircularMemoryList::SetEndsForPostAllocate`]).

- Returns: the new element's bytes; NULL if it is larger than the cache.
