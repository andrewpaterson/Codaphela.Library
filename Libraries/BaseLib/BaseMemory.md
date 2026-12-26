## [`CBaseMemory`]

What the general memory and the data memory share.  [`CGeneralMemory`] and [`CDataMemory`] derive from it: it has the
free lists and the list of large blocks, what can be counted from them, the walk over every block, and freeing many
blocks of a free list's node at once.  The rest is each memory's own, as the header before a block and how a free list
is found differ.  It has no virtual function, and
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

### [`CBaseMemory::RemoveFromNode`]

Frees the blocks of pav from index i on that are in psNode, for each memory's RemoveMultiple.  The array is in the
order of the blocks' addresses, so a node's are together.  The node is freed whole if they are all there
(RemoveWholeNode), and otherwise they are freed one after another (RemoveElements).

- `i`: the index in pav of a block in psNode.
- `uiHeaderSize`: the size of the memory's header before each block, which starts with the block's size as an
  [`lsize`].
- Returns: how many blocks were freed; 0, with an error logged, if none was.

### [`CBaseMemory::RemoveWholeNode`]

Frees a whole free list node at once when the array holds every used element of it: the block at i is the node's first
used element, and the array's entry as many places on as the node has used elements, less one, is its last.  It then
removes the node from its list ([`CFreeList::RemoveNode`]).

- Returns: how many blocks that freed; 0 if the node wasn't freed.

### [`CBaseMemory::RemoveElements`]

Frees the blocks of pav from index i on that are in psNode: it goes on while the block's header is at or before the
node's last used element, which in a sorted array means it is in this node.

- Returns: how many blocks it freed.

### [`CBaseMemory::FillFreed`]

Fills a block about to be freed with [`MEMORY_FREED_FILL`], and its header but for the size that starts it.  It is in
the debug build only.
