## [`CDataMemory`]

A memory of free lists by size behind one collection; not a malloc replacement.  It is designed to sit behind a
collection whose allocations are alike, many small blocks of a few sizes, and isn't a replacement for
`#!text malloc` and `#!text free`: it has no lock, doesn't check for running out of memory, and gives nothing back
to the system until Compact or Kill.  It is also a debugging tool: walked, it shows what sizes a collection really
allocates.

It is [`CGeneralMemory`] made smaller, for when there are many memories and not one:

- Its free lists aren't slabbed.  A slab is 64KB, and a slab for each size class would cost each markup or map
  that much a class.  So a block's free list node can't be found from its address, and the header before each
  block keeps it ([`SDataMemoryAllocation`], 16 bytes in a 64 bit build).
- Every block has one alignment, 4 bytes ([`DATA_MEMORY_ALIGNMENT`]), which is the header's alignment; Add takes
  no alignment or offset.
- The size classes aren't its own: Init() points it at the program's [`gcDataMemoryFreeListParams`], which
  [`DataMemoryInit`] must have initialised first (and [`DataMemoryKill`] kills).  A program calls those itself.
- It doesn't number or label its blocks.

Who holds one: [`CListVariable`] for its elements, [`CMapIntString`] for its strings, and
[`CDataMemoryAllocator`], which makes it a mallocator ([`CMarkup`] keeps its tags and text in one).

A caller calls Add for a block, Grow to change its size and Remove to free it.  A size up to the largest class's
([`CMemoryFreeListParams::GetMaxFreeListElementSize`]) is an element of that class's [`CFreeList`], made when first
needed; anything larger is an allocation of its own in a linked list ([`CLinkedListBlockAligned`]).  Empty free
lists are kept until Compact.  A debug build fills a block freed into a free list with 0xef
([`MEMORY_FREED_FILL`]).

Traps:

- Add of 0 bytes crashes: no class holds a size of 0, GetOrAddFreeList logs an error and returns NULL, and Add
  allocates through it.
- Remove, Grow and GetSize read the header before the pointer they are given, so NULL crashes them, and a pointer
  that isn't one of this memory's blocks is read as if it were.
- RemoveMultiple never ends if the array holds a large block, and GetFreeList doesn't find lists that exist: see
  their sections.
- Grow of a large block inherits the fault in [`CLinkedListBlockAligned::Grow`], which can leave a block in place
  past the end of its allocation.

### [`CDataMemory::mcFreeLists`]

The free lists, in the order they were made.  A walk over the memory goes through them in this order.

### [`CDataMemory::mcLargeList`]

The blocks too large for a free list, each an allocation of its own from the system allocator.

### [`CDataMemory::mcOrder`]

The free lists sorted by stride ([`SFreeListDesc`]), searched when a size class has no list in
mcFreeListsByParams.

### [`CDataMemory::mpcFreeListParams`]

The size classes, which the memory doesn't own: [`gcDataMemoryFreeListParams`] or the caller's.  Kill sets it to
NULL.

### [`CDataMemory::mcFreeListsByParams`]

The free lists by the index of their size class, with NULL where there is none yet, so that Add finds its list
without a search.

### [`CDataMemory::Init`]

Initialises the memory with no blocks and no free lists.  Init() uses the program's size classes,
[`gcDataMemoryFreeListParams`].

- `pcFreeListParams`: the size classes to use, which must have been initialised with an
  [`SDataMemoryAllocation`]'s size as the header and must outlive the memory.

### [`CDataMemory::Kill`]

Frees every free list with its nodes and every large block.  Blocks still allocated are freed with them.  The size
classes are left alone.

### [`CDataMemory::ReInit`]

Kills the memory and initialises it again with the same size classes, which frees every block.
[`CListVariable::ReInit`] calls it.

### [`CDataMemory::Compact`]

Frees each free list that has no elements, with the node it kept aside.  No block moves.

### [`CDataMemory::Add`]

Allocates a block of iSize bytes and returns it.  The block's bytes are whatever was there.  This is a bug: a size
of 0 writes through NULL, as the class's section says.

### [`CDataMemory::Remove`]

Frees the block at pv, into its free list (found through the node in its header) or out of the large list, as its
header's size says.

- Returns: true.  A free list doesn't say whether the element was still allocated ([`CFreeList::Remove`]), so
  freeing a block twice isn't reported.

### [`CDataMemory::RemoveMultiple`]

Frees every block in pav, which it sorts by address first, so that a free list node's blocks are together: the
node is freed whole where the array holds all its used elements (RemoveNode), and otherwise its elements one after
another (RemoveElements).  [`CDataMemoryAllocator::FreeMultiple`] calls it.

This is a bug: after freeing a large block it doesn't move on to the next entry.  It frees the same block again,
reading the freed header each time, and never returns.  [`CGeneralMemory::RemoveMultiple`] has the step this one
lacks.

- `pav`: the blocks; the array is left sorted.
- Returns: true when every block was freed; false, with an error logged, if one in a free list couldn't be.

### [`CDataMemory::GetSize`]

Returns the size the block at pv was asked for, or last grown to.  Nothing calls it.

### [`CDataMemory::GetFreeList`]

Meant to return the free list that blocks of iElementSize bytes come from, or NULL if none has been made.  This is
a bug: it searches mcOrder with [`CompareAlignedFreeListDesc`], which reads an alignment and offset that an
[`SFreeListDesc`] doesn't have, so it compares the bytes after each entry and usually returns NULL for a list that
exists.  GetOrAddFreeList searches with [`CompareFreeListDesc`].  Nothing calls it.

### [`CDataMemory::Grow`]

Changes the block at pvInitial to iSize bytes, smaller or larger, keeping its contents up to the smaller size.

- A free list block whose new size is in the same size class stays where it is: only the size in its header
  changes.
- A free list block that changes class, or a large block that becomes small enough for a free list, is allocated
  again with Add, copied, and the old one freed.
- A large block that stays large is grown by [`CLinkedListBlockAligned::Grow`], in place if it fits its allocation.

[`CListVariable::Grow`] grows an element this way.

- Returns: the block, which may have moved.

### [`CDataMemory::NumElements`]

How many blocks are allocated: the free lists' counts and the large list's.

### [`CDataMemory::ByteSize`]

Returns how many bytes the memory holds from the system: each free list's nodes ([`CFreeList::ByteSize`]) and its
own object, and the large list's allocations and its object.

### [`CDataMemory::GetFreeListParams`]

Returns the size classes the memory uses, which other memories may share.

### [`CDataMemory::StartIteration`]

Starts a walk over every allocated block and returns the first: the free lists' used elements, list after list,
then the large blocks.  The caller keeps psIterator for Iterate.  Nothing guards a walk against blocks being added
or freed during it.

- Returns: the first block, or one that isn't valid ([`SMemory::bValid`]) if the memory has none.

### [`CDataMemory::Iterate`]

Returns the next block of the walk psIterator is in, moving on to the next free list that has elements, and then
to the large blocks, as each runs out.

- Returns: the block, or one that isn't valid when the walk has ended.

### [`CDataMemory::GetTotalAllocatedMemory`]

Returns the bytes asked for by all the blocks allocated, without their headers, added up by walking them.  Nothing
calls it.

### [`CDataMemory::GetTotalAllocations`]

Returns how many blocks are allocated, counted by walking them.  Nothing calls it.

### [`CDataMemory::TestGetFreeListsHead`]

Returns the first free list made, or NULL.  Nothing calls it.

### [`CDataMemory::TestGetLargeListsHead`]

Returns the first large block's header, or NULL.  Nothing calls it.

### [`CDataMemory::NumFreeLists`]

How many free lists there are, empty ones included.  Tests check it across Compact.

### [`CDataMemory::RemoveNode`]

Frees a whole free list node at once, for RemoveMultiple, when the sorted array holds every used element of it:
psAlloc is the node's first used element, and the array's entry as many places on as the node has used elements,
less one, is the node's last.  It then removes the node from the list ([`CFreeList::RemoveNode`]).  It never does
so for the array's first entry (i of 0), which RemoveElements frees instead; why it leaves that one out the code
doesn't say.

- `i`: the index in pav of psAlloc's block.
- Returns: how many blocks that freed; 0 if the node wasn't freed.

### [`CDataMemory::RemoveElements`]

Frees the blocks of pav from index i on that are in psNode, for RemoveMultiple: it goes on while the block's header
is at or before the node's last used element.

- Returns: how many blocks it freed.

### [`CDataMemory::GetOrAddFreeList`]

Returns the free list for a size's class, making it if there is none.  It looks in mcFreeListsByParams by the
class's index; the first time for a class it searches mcOrder by stride, and makes a free list of the class's list
size, aligned to 4, if none is there.

- Returns: the free list; NULL, with an error logged, if no class holds the size, which is so for 0 and when the
  size classes were never initialised ([`DataMemoryInit`]).

### [`CDataMemory::AllocateInFreeList`]

Takes an element from pcFreeList, writes the header at its start (the size and the element's node) and returns the
bytes after the header.

### [`CDataMemory::DeallocateInFreeList`]

Gives a block's element back to its free list, through the node in its header.  A debug build first fills the
header after its size, and the block, with [`MEMORY_FREED_FILL`].  The list is kept even if this was its last
element.

- Returns: what [`CFreeList::Remove`] returns, which is true whether or not the element was allocated.

### [`CDataMemory::FreeFreeList`]

Frees a free list for Compact: clears its entries in mcFreeListsByParams, takes its entry out of mcOrder (found by
the stride worked out from the list's own), kills it and removes it from mcFreeLists.

### [`CDataMemory::AllocateInLargeList`]

Allocates a large block: an element of the large list of uiSize bytes and a header, aligned to 4, with the header's
node set to NULL.

- Returns: the bytes after the header.

### [`CDataMemory::DeallocateInLargeList`]

Unlinks a large block from the large list and frees its allocation ([`CLinkedListBlockAligned::Remove`]).

- Returns: true.

### [`CDataMemory::CopyAllocation`]

Copies the smaller of the two sizes' bytes from pvSource to pvDest, for Grow.
