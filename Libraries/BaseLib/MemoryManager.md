## [`SMMNode`]

The header before each block of a memory manager's heap: its links and size.  A [`CMemoryManager`] writes one at the
start of every block in its heap, used or not, and the bytes it hands out follow it.  The header is also the block's
node in the manager's linked list ([`SLLNode`]), which joins the blocks in the order of their addresses.

A block's size counts this header, and is 23 bits: the low 16 in uiSize and the high 7 in uiFlags.  A block the
manager has taken out of its list is marked with NULL links, a uiSize of 0xffff and a uiFlags of 0xff.

### [`SMMNode::uiSize`]

The low 16 bits of the block's size in bytes, header included.

### [`SMMNode::uiFlags`]

Bit 7 ([`MM_NODE_USED`]) is set while the block is allocated; bits 6 to 0 ([`MM_NODE_SIZE_MASK`]) are the high 7
bits of the block's size.

## [`CMemoryManager`]

A heap in a range of memory it is given, its blocks in one linked list.  Init takes the range's first and last
byte, Allocate returns bytes from it and Deallocate gives them back.  Only TestMemoryManager uses it, and it has two
faults that make it unsafe for anything else as it stands.

How it works:

- The heap is filled from its start.  Each block is an [`SMMNode`] and then its bytes, and a new block starts where
  the last one ends: nothing is aligned.
- Allocate looks for an unused block that is big enough, from the newest block back to the oldest, and takes the
  first it finds.  If the block is more than a header and four bytes bigger than needed, the rest is split off as a
  new unused block.  With no unused block it adds a block after the last one, if the heap has room.
- Deallocate marks a block unused and joins it with the unused blocks either side into one.  When the last block is
  freed, it and any unused blocks before it are taken off the list, so the last block is always a used one and the
  room after it is the heap's free end.
- A block's size with its header can be at most [`MM_MAX_SIZE`], 0x4fffff bytes.

The manager also keeps up to 32 unused blocks in an array, the empty cache ([`MM_EMPTY_NODE_CACHE_SIZE`]).
Deallocate adds each joined block to it and takes out the blocks the join swallowed.  Nothing reads it: Allocate
walks the list and doesn't look in the array, and doesn't take a block out of the array when it uses it again.

Two bugs:

- A block of 64KB or more reads back as smaller.  [`GetMMNodeDataSize`], which every size is read through, returns
  only the low 16 bits; it ors the high bits into the node's 16 bit field, where they are lost, and not into what it
  returns.  The block added after such a block is placed inside it, so the two overlap.  The tests' heaps are 64KB
  at most.
- Allocating again from an unused block smaller than a header and four bytes, one freed after being asked for with
  1 to 3 bytes, corrupts the list.  AllocateNodeInUnused's check of whether to split takes more from the size than
  the size is, the result wraps round, and it splits a block with nothing left over: the new block is the next
  block's own address, which is then linked after itself.

### [`CMemoryManager::mcLinkedList`]

The blocks, used and unused, in the order of their addresses.  Its nodes are the blocks' headers in the heap, so
the list allocates nothing.

### [`CMemoryManager::mpvHeapStart`]

The heap's first byte, where the first block goes.

### [`CMemoryManager::mpvHeapEnd`]

The heap's last byte, included: the heap is mpvHeapEnd less mpvHeapStart plus one bytes.

### [`CMemoryManager::mapsEmpty`]

The empty cache: up to 32 unused blocks, with NULL in the entries not used.  InsertEmptyIntoCache and
EvictUnsedEmptyCache keep it; nothing reads it to allocate.

### [`CMemoryManager::muiEmptyCacheSize`]

One more than the highest entry of mapsEmpty that has been filled, lowered again as the top entries are cleared.

### [`CMemoryManager::muiCacheSize`]

How many entries of mapsEmpty may be used: 32 from Init, 0 after DisableEmptyCache.

### [`CMemoryManager::mbCacheFull`]

Whether InsertEmptyIntoCache found no free entry, after which it adds nothing until EvictUnsedEmptyCache clears
one.  DisableEmptyCache sets it for good.

### [`CMemoryManager::Init`]

Initialises the manager with no blocks over the memory from pvHeapStart to pvHeapEnd, and an empty cache of 32
entries.  The memory is the caller's and isn't touched until the first Allocate.

- `pvHeapEnd`: the heap's last byte, not the byte after it.

### [`CMemoryManager::Kill`]

Clears the empty cache and the list and sets the heap's ends to NULL.  It doesn't free the heap's memory, which
isn't its own.

### [`CMemoryManager::Allocate`]

Returns uiSize bytes from the heap: from the newest unused block that is big enough (AllocateNodeInUnused), or
else from a new block after the last (AllocateNodeAfterEnd).  The bytes are whatever was there.

- Returns: the bytes; NULL for a size of 0, for a size that with its header is over [`MM_MAX_SIZE`], or when no
  unused block is big enough and the heap's end has no room.

### [`CMemoryManager::Deallocate`]

Frees the block pvData was returned for; NULL is ignored.  It clears the block's used bit.  If the block is the
last, DeallocateLastNode takes it off the list.  Otherwise it finds the first of the run of unused blocks the block
is now in, takes the unused blocks after that one off the list, and sets the first one's size to reach the next
used block.  It then takes the blocks it swallowed out of the empty cache and puts the joined block in.

It doesn't check that pvData is a block of this heap or that the block is used.

### [`CMemoryManager::DisableEmptyCache`]

Stops blocks being added to the empty cache, by setting its size to 0 and marking it full.  Most of the tests call
it straight after Init.  The heap allocates the same with or without it, since nothing reads the cache.

### [`CMemoryManager::StartIteration`]

Returns the first block of the heap, used or not, or NULL if there are none.

### [`CMemoryManager::Iterate`]

Returns the block after psNode in the heap, or NULL after the last.  psNode mustn't be NULL.

### [`CMemoryManager::GetNumAllocations`]

How many blocks the heap has: the used ones, and with bIncludeUnused the unused ones between them too.

### [`CMemoryManager::GetUnusedAllocationSize`]

Returns the bytes in unused blocks, their headers included.

### [`CMemoryManager::GetUsedAllocationSize`]

Returns the bytes in used blocks, their headers included, by the sizes the blocks record.  A block that was reused
without being split records the size asked for, which can be a few bytes less than it spans.

### [`CMemoryManager::GetRemaingTailSize`]

Returns the bytes between the last block's end and the heap's end, or the whole heap if there are no blocks.

### [`CMemoryManager::GetTotalSize`]

Returns the heap's size in bytes.

### [`CMemoryManager::AllocateNodeInUnused`]

Marks an unused block used with the size asked for and returns its bytes.  If the block is more than a header and
four bytes bigger than that, it makes the rest a new unused block, linked after this one, reaching to the next
block.  The class's section says how its check goes wrong for a block smaller than a header and four bytes.

- `uiUnusedNodeSize`: the unused block's size, header included.
- `uiAllocateSize`: the size wanted, header included.

### [`CMemoryManager::AllocateNodeAfterEnd`]

Adds a used block of uiSize bytes, header included, straight after the last block, or at the heap's start if there
are none.  It finds where the last block ends from its recorded size, which is where a block of 64KB or more goes
wrong.

- Returns: the block's bytes; NULL if it doesn't fit before the heap's end.

### [`CMemoryManager::DeallocateLastNode`]

Takes psNode off the list, and then each block before it for as long as they are unused, marking each as removed.
Deallocate calls it for the last block, so the heap's free end starts after the last used block.

### [`CMemoryManager::ClearEmptyCache`]

Sets every entry of the empty cache to NULL and its count to 0.

### [`CMemoryManager::EvictUnsedEmptyCache`]

Clears the entries of the empty cache that point at psAltered or at anything between it and the block after it:
the blocks a join has just swallowed.  It lowers muiEmptyCacheSize past the cleared entries at the top, and marks the
cache as no longer full if it cleared any.

### [`CMemoryManager::InsertEmptyIntoCache`]

Puts psEmpty in the first NULL entry of the empty cache, raising muiEmptyCacheSize if that entry is above it.  If
every entry is taken it marks the cache full, and it does nothing while the cache is marked full.
