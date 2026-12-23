## [`CGeneralMemory`]

A memory of slabbed free lists by size and alignment; not a malloc replacement.  It is designed to sit behind
several collections whose allocations are alike: many small blocks, of a few sizes, made and freed often.  It isn't a
replacement for `#!text malloc` and `#!text free`: it has no lock, it doesn't check for running out of memory, and
it gives nothing back to the system until Compact or Kill.

Who drives it:

- [`gcMemory`] is the program's one, which [`MemoryInit`] initialises and [`MemoryKill`] kills, and which
  [`CGlobalMemoryAllocator`] ([`gcMemoryAllocator`]) hands to collections as a mallocator.
- A [`CMemoryAllocator`] holds one of its own.  StandardLib's [`CUnknowns`] makes one for its objects when it isn't
  given a mallocator.

A caller calls Add for a block, Grow to change its size, and Remove to free it, or RemoveMultiple to free many at
once.  Kill frees every block still allocated.

How it works:

- Sizes are divided into classes ([`CMemoryFreeListParams`]).  A size up to the largest class's
  ([`CMemoryFreeListParams::GetMaxFreeListElementSize`], 2,024 bytes with the default classes in a 64 bit build) is
  given an element of a [`CFreeList`]; there is a free list for each class, alignment and offset asked for, made
  when first needed.  Anything larger is an allocation of its own in a linked list
  ([`CLinkedListBlockAligned`]).
- Each block has an [`SGeneralMemoryAllocation`] straight before it: its size, its number and four characters of
  label.  Remove and Grow read the size there to know which kind of block they have.
- The free lists' nodes are 64KB slabs, so a block's node, and from it the free list, is found from the block's
  address ([`CFreeList::GetSlabNode`]) with no search and no pointer in the header.
- A free list with no elements left is kept, so that allocating and freeing one block over and over doesn't make and
  destroy a list each time.  Compact frees the empty ones.

The alignment asked for is the header's, not the block's.  The free list aligns its elements, and the large list
its allocations, and each starts with the header; the bytes handed out come 24 bytes later in a 64 bit build and 16
in a 32 bit one.  So an alignment of 8 holds for the bytes too, and one of 16 doesn't in a 64 bit build: a block
asked for at 16 comes 8 past a multiple of 16.  The offset is passed on only to the large list.  A free list is
always made with an offset of 0, though blocks asked for with different offsets get free lists of their own.

For finding leaks, every Add is numbered (muiAllocCount), each block's header keeps its number, and BreakOnAdd
breaks into the debugger on a chosen one.  A debug build fills a block freed into a free list with 0xef
([`MEMORY_FREED_FILL`]), all but its size; large blocks aren't filled.

Traps:

- Remove, Grow, GetSize, GetNode and SetDebugName read the header before the pointer they are given, so NULL crashes
  them.  Add returns NULL for a size of 0, which then can't be given to any of them.
- A pointer that isn't a block of this memory isn't noticed: the bytes before it are read as a header.
- Grow of a large block inherits the fault in [`CLinkedListBlockAligned::Grow`], which can leave a block in place
  past the end of its allocation.

### [`CGeneralMemory::mcFreeLists`]

The free lists, in the order they were made.  A walk over the memory goes through them in this order.

### [`CGeneralMemory::mcLargeList`]

The blocks too large for a free list, each an allocation of its own from the system allocator.

### [`CGeneralMemory::mcOrder`]

The free lists sorted by stride, alignment and offset ([`SAlignedFreeListDesc`]), searched to find the list for a
size class at an alignment and offset.  The stride is that of the class's list size, the header included.

### [`CGeneralMemory::mcFreeListParams`]

The size classes.  Init makes the default ones or none; GetFreeListParams returns it so that a caller can add its
own before the first Add.

### [`CGeneralMemory::muiDefaultAlignment`]

The alignment Add(iSize) asks for.  It is 8 bits.  Init doesn't check it: with one that isn't a power of two up to
128, every Add(iSize) returns NULL.

### [`CGeneralMemory::mcDefaultFreeLists`]

The free lists for the default alignment and no offset, by the index of their size class, with NULL where there is
none yet.  Nearly every Add is one of these, and finds its list here without searching mcOrder.

### [`CGeneralMemory::muiAllocCount`]

How many times Add has been called, including for a size of 0.  Each block's header is given the count at its Add
([`SGeneralMemoryAllocation::uiAllocCount`]).

### [`CGeneralMemory::muiBreakAlloc`]

The number of the Add to break on, set by BreakOnAdd.

### [`CGeneralMemory::mbBreakOnAlloc`]

Whether Add checks for muiBreakAlloc.  BreakOnAdd sets it, and nothing clears it but Init.

### [`CGeneralMemory::Init`]

Initialises the memory with no blocks and no free lists.  Init() takes a default alignment of 4.

- `uiDefaultAlignment`: the alignment of blocks from Add(iSize); only its low 8 bits are kept.
- `bDefaultFreeListParams`: true for the default size classes; false for none, when the caller must add its own
  ([`CMemoryFreeListParams::AddParamBlock`]) before the first Add.

### [`CGeneralMemory::Kill`]

Frees every free list with its slabs, every large block, and the size classes.  Blocks still allocated are freed
with them.

### [`CGeneralMemory::Compact`]

Frees each free list that has no elements, with the node it kept aside.  Lists with any element are left as they
are: no block moves.

### [`CGeneralMemory::Add`]

Allocates a block of iSize bytes and returns it.  Add(iSize) asks for the default alignment.  The block's bytes
are whatever was there.  If BreakOnAdd named this call's number, it first prints a line and breaks into the
debugger.  Every call adds one to muiAllocCount, but for one whose alignment or offset is refused.

- `iSize`: the block's size in bytes.
- `uiAlignment`: the alignment of the block's header; see the class's section for what that gives the block.
- `iOffset`: how far past a multiple of the alignment the header starts, for a large block only.
- Returns: the block; NULL for a size of 0, or an alignment or offset blocks can't be given (CanAlign).

### [`CGeneralMemory::Remove`]

Frees the block at pv, into its free list or out of the large list as its header's size says.

- Returns: true.  A free list doesn't say whether the element was still allocated
  ([`CFreeList::Remove`]), so freeing a block twice isn't reported.

### [`CGeneralMemory::RemoveMultiple`]

Frees every block in pav, which it sorts by address first.  Sorted, the blocks of one free list node are together,
so where the array holds all of a node's used elements the node is freed whole (RemoveNode), and otherwise its
elements one after another without finding the node again (RemoveElements).  Large blocks are freed singly.  A debug
build fills each block's bytes with 0xcc first.  [`CMemoryAllocator::FreeMultiple`] calls it, for StandardLib's
[`CUnknowns`] to free many objects at once.

- `pav`: the blocks; the array is left sorted.  A block twice in it isn't guarded against.
- Returns: how many blocks were freed, which is all of them unless one failed and an error was logged.

### [`CGeneralMemory::GetSize`]

Returns the size the block at pv was asked for, or last grown to.

### [`CGeneralMemory::GetNode`]

Returns the free list node the block at pv is in, or NULL for a large block.  StandardLib's [`CUnknowns`] prints it
when it dumps its objects.

### [`CGeneralMemory::GetFreeList`]

Returns the free list that blocks of iElementSize bytes come from at an alignment and offset, or NULL if none has
been made yet or blocks can't be given them (CanAlign).  GetFreeList(iElementSize) asks for the default alignment and
no offset.  The size must be one that goes in a free list, from 1 to
[`CMemoryFreeListParams::GetMaxFreeListElementSize`]: 0 and larger sizes aren't checked.  Only tests call it.

### [`CGeneralMemory::Grow`]

Changes the block at pvInitial to iSize bytes, smaller or larger, keeping its contents up to the smaller size.

- A free list block whose new size is in the same size class stays where it is: only the size in its header
  changes.
- A free list block that changes class, or a large block that becomes small enough for a free list, is allocated
  again with Add at the old block's alignment, copied, and the old one freed.  It gets a new number.
- A large block that stays large is grown by [`CLinkedListBlockAligned::Grow`], in place if it fits its allocation.

- Returns: the block, which may have moved; NULL if iSize is 0, when the block has been freed.

### [`CGeneralMemory::SetDebugName`]

Copies four characters into the label in the header of the block at pv.  Nothing calls it: [`CUnknowns`] writes
through the address [`CMemoryAllocator::Malloc`] gives it.

### [`CGeneralMemory::BreakOnAdd`]

Makes the Add whose number is uiAllocCount print a line and break into the debugger ([`BREAK`]).  The first Add
after Init is number 0.  It is for a second run, once a first has named a leaked block by its number.

### [`CGeneralMemory::NumElements`]

How many blocks are allocated: the free lists' counts and the large list's.

### [`CGeneralMemory::ByteSize`]

Returns how many bytes the memory holds from the system: each free list's nodes ([`CFreeList::ByteSize`]) and its
own object, and the large list's allocations and its object.  A free list's slabs count whole, used or not.

### [`CGeneralMemory::GetFreeListParams`]

Returns the size classes, to read or, before the first Add, to change.

### [`CGeneralMemory::GetDefaultAlignment`]

Returns the alignment Add(iSize) asks for.

### [`CGeneralMemory::StartIteration`]

Starts a walk over every allocated block and returns the first: the free lists' used elements, list after list,
then the large blocks.  The caller keeps psIterator for Iterate.  Nothing guards a walk against blocks being added
or freed during it.

- Returns: the first block, or one that isn't valid ([`SMemory::bValid`]) if the memory has none.

### [`CGeneralMemory::Iterate`]

Returns the next block of the walk psIterator is in, moving on to the next free list that has elements, and then
to the large blocks, as each runs out.

- Returns: the block, or one that isn't valid when the walk has ended.

### [`CGeneralMemory::GetTotalAllocatedMemory`]

Returns the bytes asked for by all the blocks allocated, without their headers, added up by walking them.  The
index tree tests check it for leaks.

### [`CGeneralMemory::GetTotalAllocations`]

Returns how many blocks are allocated, counted by walking them: what NumElements returns without the walk.

### [`CGeneralMemory::TestGetFreeListsHead`]

Returns the first free list made, or NULL, for tests.

### [`CGeneralMemory::TestGetLargeListsHead`]

Returns the first large block's header, or NULL, for tests.

### [`CGeneralMemory::NumFreeLists`]

How many free lists there are, empty ones included.  Nothing calls it.

### [`CGeneralMemory::RemoveNode`]

Frees a whole free list node at once, for RemoveMultiple, when the sorted array holds every used element of it.
That is so when psAlloc is the node's first used element and the array's entry as many places on as the node has
used elements, less one, is the node's last.  It then removes the node from the list ([`CFreeList::RemoveNode`]).

- `i`: the index in pav of psAlloc's block.
- Returns: how many blocks that freed; 0 if the node wasn't freed.

### [`CGeneralMemory::RemoveElements`]

Frees the blocks of pav from index i on that are in psNode, for RemoveMultiple: it goes on while the block's header
is at or before the node's last used element, which in a sorted array means it is in this node.

- Returns: how many blocks it freed.

### [`CGeneralMemory::CanAlign`]

Whether blocks can be given an alignment and offset: a power of two up to 128, and from -128 to 127.  An alignment
that isn't a power of two would put a free list's elements outside its slabs.

### [`CGeneralMemory::FindFreeList`]

Looks in mcOrder for the free list for elements of iListSize bytes, header included, at an alignment and offset.

- `psDesc`: filled in with what is searched for, and no free list.
- `piIndex`: the list's place in mcOrder, or the place it goes if it isn't there.
- Returns: whether it is there.

### [`CGeneralMemory::GetOrAddFreeList`]

Returns the free list for a size's class at an alignment and offset, making it if there is none.  With the default
alignment and no offset it looks in mcDefaultFreeLists first.  Otherwise, and the first time for a class, it
searches mcOrder, and makes a new slabbed free list of the class's list size at the alignment if none is there.

The new free list is always given an offset of 0, whatever iOffset is: iOffset only chooses which entry of mcOrder
the list is under.

Classes whose list sizes come to the same stride at the alignment share a list, as each element then has room for the
largest of them with its header.

- Returns: the free list; NULL for an alignment or offset blocks can't be given (CanAlign).

### [`CGeneralMemory::AllocateInFreeList`]

Takes an element from pcFreeList, writes the header at its start (the size, the present allocation count and a
label of four -1s) and returns the bytes after the header.

### [`CGeneralMemory::DeallocateInFreeList`]

Gives a block's element back to its free list, finding the node from the address.  A debug build first fills the
header after its size, and the block, with [`MEMORY_FREED_FILL`].  The list is kept even if this was its last
element.

- Returns: what [`CFreeList::Remove`] returns, which is true whether or not the element was allocated.

### [`CGeneralMemory::FreeFreeList`]

Frees a free list for Compact: clears its entries in mcDefaultFreeLists, takes its entry out of mcOrder (found by
its pointer, since the entry's key can't be worked out again from the list), kills it and removes it from
mcFreeLists.

### [`CGeneralMemory::AllocateInLargeList`]

Allocates a large block: an element of the large list of uiSize bytes and a header, at the alignment and offset
given, with the header filled in as AllocateInFreeList fills it.

- Returns: the bytes after the header.

### [`CGeneralMemory::DeallocateInLargeList`]

Unlinks a large block from the large list and frees its allocation ([`CLinkedListBlockAligned::Remove`]).

- Returns: true, unless psAlloc is NULL.

### [`CGeneralMemory::CopyAllocation`]

Copies the smaller of the two sizes' bytes from pvSource to pvDest, for Grow.
