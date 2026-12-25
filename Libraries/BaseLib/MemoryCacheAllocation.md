## [`CMemoryCacheAllocation`]

One cache allocation in progress: where it goes and which elements it evicts.  [`CMemoryCache::Allocate`] makes one
on the stack for each call.  [`CMemoryCache::PreAllocate`] fills it in, Allocate hands each evicted element to the
eviction callback, and [`CMemoryCache::PostAllocate`] reads it to link the new element in.  [`CMemoryCache`] is a
friend and reads the fields directly.

The descriptors it lists are whole until [`CMemoryCache::PostAllocate`] writes the new element's descriptor, which can
be over one of them.

### [`CMemoryCacheAllocation::muiSize`]

The size asked for in bytes, without the descriptor.  Init sets it.

### [`CMemoryCacheAllocation::mapEvictedCacheDescriptors`]

The descriptors of the elements in the new one's way, oldest first, as addresses.  [`CMemoryCache::PreAllocate`] fills
it with what [`CCircularMemoryList::FindOverlapping`] finds.

### [`CMemoryCacheAllocation::mpsDescriptor`]

Where the new element's descriptor goes, set by [`CMemoryCache::PreAllocate`].  Until
[`CMemoryCache::PostAllocate`] has run, what is there is old bytes, not a descriptor.

### [`CMemoryCacheAllocation::muiCachedSize`]

muiSize plus the cache's descriptor size: the bytes the new element takes in the cache.

### [`CMemoryCacheAllocation::Init`]

Initialises it for an element of uiSize bytes, with no place chosen and nothing to evict.

### [`CMemoryCacheAllocation::Kill`]

Frees the array of evicted descriptors.

### [`CMemoryCacheAllocation::HasOverlaps`]

Whether any element is in the new one's way, so that something must be evicted.

### [`CMemoryCacheAllocation::Get`]

Returns the descriptor of the evicted element at iIndex, 0 being the oldest.

### [`CMemoryCacheAllocation::NumElements`]

How many elements are to be evicted.

### [`CMemoryCacheAllocation::Dump`]

Prints a line for each evicted element: its length, address and links in hexadecimal, four bytes of each, and up to
80 of its bytes.  Nothing calls it: it is for debugging.

- `iDescriptorSize`: the cache's descriptor size, to find each element's bytes.
