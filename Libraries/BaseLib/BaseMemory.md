## [`CBaseMemory`]

What the general memory and the data memory share.  [`CGeneralMemory`] and [`CDataMemory`] derive from it: it has the
free lists and the list of large blocks, what can be counted from them, and the walk over every block.  The rest is each
memory's own, as the header before a block and how a free list is found differ.  It has no virtual function, and
nothing in BaseLib takes or holds a CBaseMemory.

### [`CBaseMemory::mcFreeLists`]

The free lists, in the order they were made.  A walk over the memory goes through them in this order.

### [`CBaseMemory::mcLargeList`]

The blocks too large for a free list, each an allocation of its own from the system allocator.

### [`CBaseMemory::NumElements`]

How many blocks are allocated: the free lists' counts and the large list's.

### [`CBaseMemory::ByteSize`]

Returns how many bytes the memory's blocks take from the system: each free list's nodes ([`CFreeList::ByteSize`]) and
its own object, and the large list's allocations and its object.  A free list's slabs count whole, used or not.  The
empty node a free list keeps aside to use again isn't counted.

### [`CBaseMemory::GetTotalAllocations`]

Returns how many blocks are allocated, counted by walking them: what NumElements returns without the walk.

### [`CBaseMemory::TestGetFreeListsHead`]

Returns the first free list made, or NULL, for tests.

### [`CBaseMemory::TestGetLargeListsHead`]

Returns the first large block's header, or NULL, for tests.

### [`CBaseMemory::NumFreeLists`]

How many free lists there are, empty ones included.  Tests check it across Compact.

### [`CBaseMemory::StartAllocations`]

Starts a walk over every block, the free lists' first and then the large ones, and returns the first block's header, or
NULL if there are none.  Each memory's StartIteration gives what the header, whose type it knows, says of the block.

### [`CBaseMemory::IterateAllocations`]

Returns the header of the walk's next block, or NULL after the last.

### [`CBaseMemory::StartLargeList`]

Moves a walk on from the free lists to the large blocks, and returns the first one's header, or NULL if there are none.
