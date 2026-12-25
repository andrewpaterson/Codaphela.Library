## [`SFNode`]

A free list's node: the header of a block of elements and their used bits.  A [`CFreeList`] keeps its elements in
nodes, each node one allocation from the list's [`CLinkedListBlock`].  A node is, in order:

1. This header.
2. A bit for each element, set while the element is used ([`CFreeList::GetBitArray`]).  The bits take a multiple
   of four bytes, so they can be searched a 32 bit word at a time, and those past the last element stay clear.
3. iOffset bytes of padding, which bring the first element to the list's alignment and offset.
4. uiChunkSize elements, each the list's stride after the last.

How many elements a node has is fixed when it is made ([`CFreeList::AllocateNew`]).  In a list of slabs it is as
many as fit a 64KB slab.  Otherwise it grows with the list: 8, 8, 16, 32, 32, 64, 96 and 128 for the first eight
nodes, by how many nodes the list has at the time, and 256 after that.

Two memories read a node from outside the free list, to find which list an allocation belongs to when it is
freed: [`CDataMemory`] keeps the node's address in each allocation's header
([`SDataMemoryAllocation::psFreeListNode`]), and [`CGeneralMemory`] finds it from the allocation's address
([`CFreeList::GetSlabNode`]).  Both then read pcList.

### [`SFNode::bFull`]

Whether every element of the node is used.  [`CFreeList::AllocateExisting`] sets it when uiUsed reaches
uiChunkSize and takes the node off the list of nodes that aren't full; [`CFreeList::RemoveExisiting`] clears it
and puts the node back.

### [`SFNode::iOffset`]

How many bytes there are between the end of the bits and the first element: the fewest that put the element
[`CFreeList::muiOffset`] past a multiple of the list's alignment.  [`CFreeList::AllocateNew`] sets it for where the
node happens to be in memory.

It is always less than the alignment, so a signed byte holds it for an alignment up to 128.

### [`SFNode::uiUsed`]

How many of the node's elements are used.  [`CFreeList::AllocateExisting`] adds one and
[`CFreeList::RemoveExisiting`] takes one off; at 0 the free list takes the node out ([`CFreeList::Deallocate`]).

### [`SFNode::uiChunkSize`]

How many elements the node holds, used or not: a count, not bytes.  [`CFreeList::AllocateNew`] sets it.

### [`SFNode::pcList`]

The free list the node belongs to, set by [`CFreeList::AllocateNew`].  The memories read it to find the list an
allocation is freed into.

### [`SFNode::psNextNotFull`]

The next node on the free list's chain of nodes that have an unused element, or NULL at its end.  The chain lets
[`CFreeList::Add`] take a node with room without searching the full ones.  [`CFreeList::LinkNotFull`] puts a node
at the chain's head and [`CFreeList::UnlinkNotFull`] takes it out; a full node's is NULL.

### [`SFNode::psPrevNotFull`]

The node before this one on the chain of nodes that have an unused element, or NULL if this is the chain's head
([`CFreeList::mpsNotFullHead`]) or the node is full.

## [`SFreeListParams`]

What a free list is initialised with: element size, alignment and offset.  [`CFreeList::GetParams`] fills one from
a list, and the three values given to [`CFreeList::Init`] make a list like it.  It is four bytes with no padding:
[`CFreeListAllocator::Write`] writes them to a file as they are in memory, and [`CFreeListAllocator::Read`] reads
them back and initialises its free list from them.

Whether a list's nodes are slabs isn't in it.

### [`SFreeListParams::uiAlignment`]

The elements' alignment in bytes ([`CFreeList::muiAlignment`]).

### [`SFreeListParams::iOffset`]

The offset the list was initialised with, kept in a signed byte ([`CFreeList::miSuppliedOffset`]): how far past a
multiple of the alignment each element starts.  It isn't the offset the list works with
([`CFreeList::GetOffset`]), which is this one brought into the range of the alignment.

### [`SFreeListParams::uiElementSize`]

How many bytes an element holds ([`CFreeList::muiElementSize`]), without the padding that makes the stride.

## [`SFreeListIterator`]

Where a walk over a free list's used elements has got to.  The caller declares one and gives it to
[`CFreeList::StartIteration`], which returns the first used element, then to [`CFreeList::Iterate`] for each one
after, until that returns NULL.  The elements come in the order of the list's nodes and of their places in each
node, not the order they were added in.  StandardLib's [`CIterables`] walks its lists this way.

[`CFreeList::RemoveDuringIteration`] removes the element the iterator is at and steps the iterator back to the
used element before it, in that node or one before, so the next [`CFreeList::Iterate`] returns the element after the
one removed.  When no used element is before it in the list it sets psCurrent to NULL, and the next
[`CFreeList::Iterate`] starts at the list's first element, which is then the one after.

Removing the iterator's own element with [`CFreeList::Remove`] instead can leave psCurrent naming a node the list
has taken out, when the element was the node's last.

### [`SFreeListIterator::psCurrent`]

The node the walk is in.  It is NULL when the list was empty, when the walk has passed the last element, and
after a removal that found no used element earlier in the list; [`CFreeList::Iterate`] treats NULL as a walk not yet
started and starts one.

### [`SFreeListIterator::iPosition`]

Which element of psCurrent the walk is at, counted from 0.  [`CFreeList::Iterate`] sets it to 0 as it passes the
last element, and a removal that found no used element earlier in the list sets it to [`ARRAY_ELEMENT_NOT_FOUND`].
[`CFreeList::StartIteration`] on an empty list leaves it as it was.

## [`CFreeList`]

A pool of elements of one size, allocated in nodes and reused when freed.  Add returns an element and Remove
gives it back; an element's address never changes while it is used.  The list allocates a node ([`SFNode`]) of
many elements at a time, with a bit for each element that says whether it is used, so an Add is usually a bit
set in a node it already has.

It is what BaseLib builds on when it needs many objects of one size: [`CGeneralMemory`] and [`CDataMemory`] have
one for each size class, and [`CListBlock`], [`CRedBlackTree`], the dense and sparse arrays,
[`CFileNodeDirectory`] and [`CFreeListAllocator`] each keep their nodes or elements in one, as StandardLib's
[`CIterables`] and [`CClasses`] do.

How it is driven: Init with the element's size, and its alignment and offset if 4 and 0 won't do; then Add,
Remove and the walks; then Kill, which frees every node whatever is still used.

How it works:

- The counts are kept, not walked.  A node has its own count of used elements and the list has the total, and
  the nodes with an unused element are on a chain of their own, so Add, NumElements and HasElements take the
  same time however big the list is.  The first unused element of a node is found a 32 bit word of bits at a
  time ([`FindFirstClearBit(uint32)`]).
- Remove(pvData) has to find the node an element is in, by walking the nodes.  It walks even in a list of slabs.  A
  caller that knows the node passes it instead: Add gives it, and in a list of slabs the caller can get it from the
  element's address with GetSlabNode.
- A node left with no used elements is taken out.  One such node is kept aside for the next time a node is
  needed, and any other is freed, so a list that fills and empties across a node's end doesn't allocate each
  time.
- A list of slabs (the last Init's bSlabs) takes each node as a 64KB slab from [`gcSlabAllocator`]; any other
  takes its nodes from [`gcSystemAllocator`] and makes them bigger as the list grows.

An element's size and stride are kept in 16 bits and the alignment in 8, and Init refuses more.  Elements aren't cleared, when they are added or
when they are freed.  An Add that needs a node and can't have one returns NULL.  The list has no lock.

### [`CFreeList::mcList`]

The nodes, each a node of this linked list with an [`SFNode`] at its start.  Its mallocator is
[`gcSlabAllocator`] for a list of slabs and [`gcSystemAllocator`] otherwise.

### [`CFreeList::mpsUnused`]

The one emptied node kept aside, taken off mcList but not freed, or NULL.  Deallocate puts a node here, AllocateNew
takes it back before it allocates a new one, and Kill frees it.

### [`CFreeList::mpsNotFullHead`]

The head of the chain of nodes that have an unused element, or NULL if every node is full.  Add takes its node
from here.

### [`CFreeList::muiNumElements`]

How many elements are used, over every node.

### [`CFreeList::muiOffset`]

The offset the elements are placed with: the offset given to Init brought into the range 0 to the alignment less
one.  Each element starts this far past a multiple of the alignment.

### [`CFreeList::miSuppliedOffset`]

The offset as it was given to Init, kept in a signed byte, for GetParams.

### [`CFreeList::muiAlignment`]

The elements' alignment in bytes.

### [`CFreeList::muiMagic`]

Init sets it to [`FREE_LIST_MAGIC`] and nothing reads it.

### [`CFreeList::muiStride`]

How many bytes there are from one element's start to the next in a node: the element size and muiOffset, rounded
up to the alignment.

### [`CFreeList::muiElementSize`]

How many bytes an element holds, as Init was given it.

### [`CFreeList::mbSlabs`]

Whether every node is a whole slab, so that the node holding an element is found by masking the element's
address (GetSlabNode).  Init sets it.

### [`CFreeList::Init`]

Initialises the list with no nodes for elements of uiElementSize bytes.  The shorter forms fill in the rest: an
alignment of 4, an offset of 0, and no slabs.

An element size or alignment the list can't have logs an error and leaves a list that can be killed but holds nothing:
Add returns NULL.  One with an element size of 0 and an offset of 0 does the same without an error.

- `uiElementSize`: the element's size in bytes; the stride it gives ([`CFreeList::muiStride`]) must be under 64 KB.
- `uiAlignment`: the elements' alignment in bytes, 1 to [`FREE_LIST_MAX_ALIGNMENT`].
- `iOffset`: how far past a multiple of the alignment each element starts; a negative one counts back from the
  multiple.  A memory uses it to align the data that follows a header at the element's start.
- `bSlabs`: true for each node to be a 64KB slab from [`gcSlabAllocator`].  Add returns NULL if an element doesn't
  fit a slab.

### [`CFreeList::Kill`]

Frees the node kept aside and every node of the list, with whatever elements are still used, and sets the sizes
and counts to 0.

### [`CFreeList::Add`]

Add(ppsNode) marks an unused element used and returns it.  It takes the first node on the chain of nodes that
aren't full, or allocates a node if there is none, and the first unused element in it.  The element's bytes are
whatever was there.

Add(pvData) does the same and then copies an element's worth of bytes from pvData into it.

- `ppsNode`: if it isn't NULL, it is given the node the element is in, to pass to Remove(psNode, pvData) later.
- Returns: the element; NULL if a node was needed and AllocateNew couldn't make one.

### [`CFreeList::Remove`]

Marks an element unused, and takes its node out of the list if that was the node's last used element.

Remove(pvData) finds the node by walking the nodes for the one whose elements pvData is among (FindNode).  It
doesn't check that pvData is an element's start: a pointer into the middle of one removes that element.

Remove(psNode, pvData) is for a caller that knows the node, and doesn't search.

- Returns: Remove(pvData) false if pvData is NULL, isn't in any node, or the element isn't used.
  Remove(psNode, pvData) true whenever both are given, whether or not the element was used.

### [`CFreeList::Get`]

Returns the used element numbered iElement in the order a walk returns them, by walking from the first.  So it
takes longer the further on the element is, and a loop that calls it for each element in turn takes the square
of their number; StartIteration and Iterate don't.  The number of an element changes as others are added and
removed.

- Returns: NULL if there are no more than iElement used elements.

### [`CFreeList::StartIteration`]

Starts a walk over the used elements: sets psIterator to the first used element of the first node and returns
it.

- Returns: NULL if the list has no nodes, which is when it has no elements.

### [`CFreeList::Iterate`]

Moves psIterator on to the next used element, in the same node or a later one, and returns it.  An iterator
whose node is NULL is started instead, as StartIteration does: one that hasn't started, one that has passed the
last element, or one a removal left that way.

- Returns: NULL when there are no more.

### [`CFreeList::RemoveDuringIteration`]

Removes the element psIterator is at and steps the iterator back, so that the next Iterate returns the element after
the one removed.  It steps back to the used element before it, into the nodes before if there is none in this one
(FindPrevAllocatedElement).  When there is none at all the iterator's node is NULL, and the next Iterate starts at the
list's first element.

- Returns: true if removing the element emptied its node and the node was taken out, false otherwise; not whether
  the element was removed.  An iterator that isn't at an element logs an error.

### [`CFreeList::Contains`]

Whether pvData is among a node's elements (FindNode).  Nothing calls it.

- `bIsAllocated`: true to answer only for a used element.

### [`CFreeList::NumElements`]

Returns how many elements are used.  It is a count that is kept.

### [`CFreeList::HasElements`]

Whether any element is used.  [`CGeneralMemory::Compact`] and [`CDataMemory::Compact`] ask it to find the lists
they can free.

### [`CFreeList::NumNodeElements`]

Returns how many of psNode's elements are used.

### [`CFreeList::NumNodes`]

How many nodes the list has, counted by walking them.  The node kept aside isn't one of them.

### [`CFreeList::GetElementSize`]

Returns how many bytes an element holds.

### [`CFreeList::GetElementStride`]

Returns how many bytes there are from one element's start to the next.

### [`CFreeList::GetNumAllocatedChunks`]

Returns how many nodes the list has, as the linked list counts them; the node kept aside isn't one.
[`CListBlock::NumBlocks`] returns it.

### [`CFreeList::GetNode`]

Returns the node numbered iNode from the list's first, by walking them.  The tests call it.

- Returns: NULL if there are no more than iNode nodes.

### [`CFreeList::GetElement`]

Returns the element at iPosition in psNode if it is used.

- Returns: NULL if psNode is NULL, iPosition is past the node's elements, or the element isn't used.

### [`CFreeList::GetOffset`]

Returns the offset the elements are placed with, 0 to the alignment less one.

### [`CFreeList::GetAlignment`]

Returns the elements' alignment in bytes.

### [`CFreeList::GetBitArray`]

Returns psNode's bits, one for each element, set while the element is used: the memory straight after the
[`SFNode`].

### [`CFreeList::FindNode`]

Walks the nodes for the one whose elements pvData is among: at or after its first element and no later than its
last one's start.

- `bIsAllocated`: true to return the node only if the element is used.
- Returns: the node; NULL if no node has it, or it isn't used and bIsAllocated is true.

### [`CFreeList::ByteSize`]

Returns how many bytes the nodes take: 64KB for each node of a list of slabs, and otherwise the nodes' sizes added up,
each with its linked list header ([`CLinkedListBlock::ByteSize`]).  The node kept aside isn't counted.

### [`CFreeList::GetFirstNodeElement`]

Returns psNode's first used element, or NULL if it has none.  The memories call it and GetLastNodeElement when
many allocations are freed together, to see whether a whole node is going.

### [`CFreeList::GetLastNodeElement`]

Returns psNode's last used element, or NULL if it has none.

### [`CFreeList::RemoveNode`]

Takes psNode out of the list with every element in it, used or not, and takes its used elements off the list's
count (Deallocate).  The memories call it to free a node whose every element is being freed, without removing
them one at a time.

### [`CFreeList::GetParams`]

Fills psParams with the alignment, the element size and the offset as it was given to Init.

### [`CFreeList::GetSlabNode`]

Returns the node that holds pvData in a list of slabs: the start of pvData's slab ([`GetSlab`]) and the linked
list's node header past it.  It reads no list, so it is static; it is only right for an element of a list that
was initialised with slabs.

### [`CFreeList::AllocateNew`]

Makes a node with every element unused and puts it at the list's tail and at the head of the chain of nodes that
aren't full.  It reuses the node kept aside if there is one.  Otherwise it allocates one: as many elements as
fit a slab for a list of slabs, and else 8 to 256 by how many nodes the list has.

- Returns: the node; NULL if there is no memory for one, an element doesn't fit a slab, or Init refused the element
  size or the alignment.

### [`CFreeList::Deallocate`]

Takes psNode out of the list: off the chain of nodes that aren't full, its used elements off the list's count,
and off the linked list.  It is kept aside if no node is, and freed if one is.

### [`CFreeList::AllocateExisting`]

Marks the element at iPosition in psNode used and counts it.  If that fills the node, it marks the node full and
takes it off the chain of nodes that aren't full.

- Returns: the element.

### [`CFreeList::LinkNotFull`]

Puts psNode at the head of the chain of nodes that aren't full.

### [`CFreeList::UnlinkNotFull`]

Takes psNode off the chain of nodes that aren't full and sets its two links to NULL.

### [`CFreeList::FindFirstFreePosition`]

Returns the position of psNode's first unused element, looking through its bits a 32 bit word at a time.  The
node mustn't be full: it doesn't stop at the node's end.

### [`CFreeList::FindNextAllocatedElement`]

Moves psIterator on to the next used element after the one it is at, in its node or a later one, skipping a
word of unused elements at a time.

- Returns: false, with the iterator's node NULL and its position 0, if there are no more.

### [`CFreeList::FindPrevAllocatedElement`]

Moves psIterator back to the used element before the one it is at, going on into the end of the node before at each
node's start.  If there is none it sets the iterator's node to NULL and its position to
[`ARRAY_ELEMENT_NOT_FOUND`].

- Returns: whether it found one.

### [`CFreeList::RemoveExisiting`]

RemoveExisiting(psNode, iPosition) marks the element unused and takes it off the counts, puts a node that was
full back on the chain of nodes that aren't, and takes the node out of the list if it has no used elements left
(Deallocate).  It does nothing to an element that isn't used.

RemoveExisiting(psNode, pvData) works the position out from the address and calls the first.

- Returns: true if the node was taken out, false if it still has used elements or the element wasn't used.

### [`CFreeList::CalculateStride`]

Returns the distance from one element's start to the next: uiElementSize and muiOffset, rounded up to the alignment.  It
is worked out in 32 bits at least, for Init to refuse one that muiStride can't hold.

### [`CFreeList::CalculateOffset`]

CalculateOffset(iOffset) returns the offset given to Init brought into the range 0 to the alignment less one
([`CalculateOffset`]).

CalculateOffset(psNode) returns how many bytes to leave between psNode's bits and its first element, for where
the node is in memory: the fewest that put the element muiOffset past a multiple of the alignment.

### [`CFreeList::CalculateBitArraySize`]

Returns how many bytes of bits a node of uiChunkSize elements has: a multiple of four with more bits than
elements, so the bits can be read a word at a time and there is always a clear one past the last element.

### [`CFreeList::CalculateNodeSize`]

Returns how many bytes a node of uiChunkSize elements needs after the linked list's header: the [`SFNode`], the
bits and the elements, with one stride more less a byte to make room for aligning the first element, unless the
alignment is 1.

### [`CFreeList::CalculateSlabChunkSize`]

Returns how many elements fit a node that is one slab, after the linked list's header, the [`SFNode`], the bits
and the room for aligning: 0 if one is too large.

### [`CFreeList::GetElementInNode`]

Returns the address of the element at iPosition in psNode, used or not, with no checks.

### [`CFreeList::IsElementInNodeAllocated`]

Whether the element at iPosition in psNode is used: its bit is set.
