## [`SCircularMemoryList`]

The header at the start of a circular memory list's block: its size and ends.  [`CCircularMemoryList::Init`] writes
it in the first bytes of the memory the list is given, and the elements follow it.

It is in the memory, not in the [`CCircularMemoryList`], so that everything about the list's contents is in the one
block.  The block can then be moved by `#!text realloc` ([`CMemoryCache::Resize`]), or be shared memory that each
process maps at an address of its own (ThreadLib's [`CSharedMemoryQueue`]), and a list pointed at it again
([`CCircularMemoryList::Remap`], [`CCircularMemoryList::InitExisting`]) finds the same elements.

For the same reason its two pointers aren't addresses.  Each is the offset of an element's descriptor from the first
byte after this header, plus one, so that the first element's is 1 and NULL still means there is none.  The class
calls such a value zero based, and an address cache based.

### [`SCircularMemoryList::muiCacheSize`]

How many bytes the elements have: the block's size less this header's.  [`CCircularMemoryList::Init`] sets it, and the
list's two Remaps set it again for the block's new size, also less this header's.

### [`SCircularMemoryList::mpsTail`]

The newest element's descriptor as an offset plus one, or NULL while the list is empty.  The next element is put
after it.

### [`SCircularMemoryList::mpsHead`]

The oldest element's descriptor as an offset plus one, or NULL while the list is empty.

## [`CCircularMemoryList`]

A ring of variable-sized elements in one block of memory, oldest to newest.  The block is the caller's: it starts
with an [`SCircularMemoryList`], and each element after that is a descriptor ([`SMemoryCacheDescriptor`], or a
larger struct that starts with one, miDescriptorSize bytes) followed by the element's bytes.  The descriptors are a
doubly linked circle, the head the oldest and the tail the newest.  Every size is in bytes, and the pointers the
public members take and return are to an element's bytes, not its descriptor.

The list doesn't add elements itself.  The two classes built on it do, each in its own way:

- [`CMemoryCache`] holds one (it is a friend) and evicts the oldest elements a new one would lie over
  ([`CMemoryCache::Allocate`]).
- [`CMemoryQueue`] derives from it and refuses a new element that would lie over one ([`CMemoryQueue::Push`]).

Both put a new element straight after the tail when it fits between there and the block's end, and at the block's
start when it doesn't, then link it in with InsertNext, OneAllocation or SetEndsForPostAllocate.  So the elements go
round the block, and the bytes between the last element and the block's end are left unused each time round.

Two kinds of descriptor pointer are in the code, and the parameters' names say which.  A cache based one is an
address.  A zero based one is what the links hold: the descriptor's offset from mpvCache plus one, as
[`SCircularMemoryList`]'s section says.  MapFromZeroBasedToCacheBased and MapFromCacheBasedToZeroBased turn one
into the other.

What isn't done:

- The list doesn't own the block: Kill doesn't free it.
- Deallocate unlinks an element but its bytes are a gap, used again only when new elements come round to it.
- Nothing checks a pointer it is given: one that isn't an element's bytes is read as if it were.
- When Init is given less memory than an [`SCircularMemoryList`], or [`CMemoryCache`] couldn't allocate, mpsDetail is
  NULL.  The list is then empty and its size is 0: the walks return NULL, nothing fits (CanCache) and
  [`CMemoryQueue::Push`] returns NULL.  IsFirst, IsLast, RemainingAfterTail, ValidateEnds and OneAllocation still read
  through it, and so does [`CMemoryQueue::Drop`].

### [`CCircularMemoryList::mpsDetail`]

The block's start, where the list's size and ends are.  Init, InitExisting and the two Remaps set it, and Kill sets
it to NULL.

### [`CCircularMemoryList::mpvCache`]

The first byte after the [`SCircularMemoryList`], where the first element goes.  Zero based pointers are offsets from
it.  It is set and cleared with mpsDetail.

### [`CCircularMemoryList::miDescriptorSize`]

How many bytes come before each element's own: an [`SMemoryCacheDescriptor`] by default.  [`CIndexedCache`] gives
its larger [`SIndexedCacheDescriptor`]'s size, which keeps an index and flags after the links.  Init and InitExisting
set it.

### [`CCircularMemoryList::Init`]

Sets the list up empty in pvCache: writes an [`SCircularMemoryList`] at its start and gives the rest to the
elements.  If uiByteSize is less than an [`SCircularMemoryList`] it sets mpsDetail and mpvCache to NULL instead.

- `pvCache`: the block, which must stay where it is until Kill or a Remap.
- `uiByteSize`: the whole block's size, header included.
- `iDescriptorSize`: the bytes before each element's own.
- `bZeroMemory`: whether to fill the elements' bytes with zeros, as Clear does.

### [`CCircularMemoryList::InitExisting`]

Points the list at a block that already holds a list, without changing the block.  ThreadLib's
[`CSharedMemoryQueue`] calls it in a process that opens a queue another process made.  uiByteSize isn't used: the
size stays what the block's header says.

### [`CCircularMemoryList::Kill`]

Sets mpsDetail and mpvCache to NULL.  It doesn't free or change the block.

### [`CCircularMemoryList::Remap`]

Tells the list where its block now is and how big.

Remap(SCircularMemoryList*, uiByteSize) is for the same contents at what may be another address: a block
`#!text realloc` moved ([`CMemoryCache::Resize`]) or shared memory mapped again ([`CSharedMemoryQueue`] calls it at
the start of every operation).  It sets mpsDetail and mpvCache, and if uiByteSize isn't the size the block's header
has, calls RemapSameMemory for the new size.  NULL sets both pointers to NULL.

Remap(void*, uiByteSize) is for memory that may be another block altogether.  If pvNewCache isn't the present block
it calls RemapDifferentMemory, which copies the elements into it; the old block is left for the caller to free.
If it is the present block it calls RemapSameMemory.  Only tests call this overload.

- `uiByteSize`: the whole block's size, header included.

### [`CCircularMemoryList::Clear`]

Empties the list by setting both ends to NULL.  The elements' bytes are left as they are unless bZeroMemory, which
fills all of them with zeros.  Zeros aren't needed, since nothing reads the bytes but through descriptors written
afterwards, and filling a large block takes time.  With no block it does nothing.

### [`CCircularMemoryList::GetSize`]

Returns how many bytes the element at pvData has, from its descriptor.  pvData must be an element's bytes: NULL is
read through.

### [`CCircularMemoryList::NumElements`]

How many elements the list holds, counted by walking them.  NumElements(iSize) counts only those of exactly iSize
bytes.

### [`CCircularMemoryList::IsEmpty`]

Whether the list has no elements: its tail is NULL, or it has no block.

### [`CCircularMemoryList::StartIteration`]

Returns the oldest element's bytes, or NULL if the list is empty, to start a walk that Iterate continues.

### [`CCircularMemoryList::Iterate`]

Returns the bytes of the element after pvCurrent, or NULL when pvCurrent is the newest: unlike GetNext it stops at
the end.

### [`CCircularMemoryList::GetFirst`]

Returns the oldest element's bytes, or NULL if the list is empty.

### [`CCircularMemoryList::GetLast`]

Returns the newest element's bytes, or NULL if the list is empty.

### [`CCircularMemoryList::GetNext`]

Returns the bytes of the element after pvCurrent.  The list is a circle, so after the newest comes the oldest: it
never returns NULL for an element.  NULL gives NULL.

### [`CCircularMemoryList::GetPrev`]

Returns the bytes of the element before pvCurrent; before the oldest comes the newest.  NULL gives NULL.

### [`CCircularMemoryList::GetDescriptorSize`]

Returns miDescriptorSize, the bytes before each element's own.

### [`CCircularMemoryList::Deallocate`]

Takes an element out of the list.  Deallocate(pvData) finds the descriptor before the bytes and calls
Deallocate(psCacheBasedDescriptor); it ignores NULL.  Deallocate(psCacheBasedDescriptor) joins the element's
neighbours to each other and moves the head or tail off it, or sets both to NULL when it was the only element.  The
element's bytes aren't touched or given to anything: see the class's section.

### [`CCircularMemoryList::GetCacheSize`]

Returns how many bytes the elements have, the block's size less its header ([`SCircularMemoryList::muiCacheSize`]).

### [`CCircularMemoryList::GetAllocatedSize`]

Returns the bytes the elements take, descriptors included, added up by walking them.  Gaps aren't counted.

### [`CCircularMemoryList::ValidateCache`]

Checks the list: that it has a block and a size, that its head and tail are right (ValidateEnds), and for every
element that its links aren't NULL, that its neighbours link back to it, that its size isn't 0 and that it ends inside
the block.  It logs the first fault found through [`gcLogger`] and stops there.  RemapDifferentMemory calls it in a
debug build and ignores the answer.

- Returns: false if it found a fault.

### [`CCircularMemoryList::ValidateEnds`]

Checks the head and tail: that both are NULL or neither is, and that neither offset is past the elements' size.  It
logs a fault through [`gcLogger`].  [`CMemoryCache::PostAllocate`] calls it before linking a new element, and ignores
the result.

- Returns: false if a check failed, or, logged too, the list has no block.

### [`CCircularMemoryList::Dump`]

Prints the element count and size, then a line for each element: its offset, length, address and links in
hexadecimal and up to 80 of its bytes.  It prints four bytes of each number, so half of an address in a 64 bit
build.  [`CMemoryCache::Dump`] calls it.

### [`CCircularMemoryList::OneAllocation`]

Makes the list hold one element, at the block's start: sets the head and tail to it and links it to itself.  The
caller sets its size.  It is how the first element is added, and how [`CMemoryCache::PostAllocate`] replaces every
element with a new one.

- Returns: the descriptor at the block's start; NULL if the list has no block.

### [`CCircularMemoryList::InsertNext`]

Links the descriptor at psCacheBasedDescriptor in after the tail and makes it the tail.  The caller has chosen the
address and sets the size afterwards.  If the list is empty it calls OneAllocation instead, which uses the block's
start whatever address was given.

- Returns: the descriptor linked in, which is the one given unless the list was empty.

### [`CCircularMemoryList::Overlaps`]

Whether uiNewSize bytes at pvCacheBasedNew share any byte with the element psExisting, descriptor and bytes.  A NULL
psExisting overlaps nothing.

### [`CCircularMemoryList::RemainingAfterTail`]

Returns how many bytes lie between the newest element's end and the block's end: the room for a new element without
going back to the start.  For an empty list that is all the elements' bytes, 0 if it has no block.

### [`CCircularMemoryList::RemainingAfter`]

Returns how many bytes lie between the end of psCacheBasedDescriptor's element and the block's end, or 0 if the
element reaches it.

### [`CCircularMemoryList::RemapDifferentMemory`]

Copies the elements into other memory and makes that the list's block.  It copies them oldest first, one straight
after another from pvNewCache, so the new list has no gaps and its head is at the start, and writes each one's links
for its new place.  It then sets mpvCache and mpsDetail (the bytes just before pvNewCache) and writes the new
header.  It doesn't check that the elements fit, and it doesn't free the old block.  In a debug build it ends with
ValidateCache.

- `pvNewCache`: where the first element goes: the new block's start plus an [`SCircularMemoryList`].
- `uiCacheSize`: the bytes the elements have in the new block.

### [`CCircularMemoryList::RemapSameMemory`]

Sets the elements' size to uiCacheSize and, if the list had gone round the block, moves the elements at the block's
start up into the room a larger block has.  It looks for the element that lies below the one before it in the list,
which is where the list went back to the start.  From that element to the tail it copies each one to straight after
the element before it in the list if it fits before the block's new end, and otherwise to the block's start, then
sets the links and the tail.  A list whose head is at the block's start, or which hasn't gone round, is left as it
is.

It is written for a block that grew.  Given a smaller size it doesn't check that the elements still fit.  An element
moved to the block's start can lie over part of its own old bytes, so it is moved with `#!text memmove` and its link to
the next one is read first.  It never lies over an element that hasn't been moved yet.

### [`CCircularMemoryList::StartDescriptorIteration`]

Returns the oldest element's descriptor, or NULL if the list is empty.

### [`CCircularMemoryList::IterateDescriptor`]

Returns the descriptor after psCacheBasedDescriptor, or NULL when that would be the head again, or when given NULL.

### [`CCircularMemoryList::GetFirstDescriptor`]

Returns the oldest element's descriptor (the head), or NULL if the list is empty.

### [`CCircularMemoryList::GetNextDescriptor`]

Returns the descriptor psCacheBasedDescriptor's next link names, which after the tail is the head.  NULL gives
NULL.

### [`CCircularMemoryList::GetPrevDescriptor`]

Returns the descriptor psCacheBasedDescriptor's previous link names, which before the head is the tail.  NULL gives
NULL.

### [`CCircularMemoryList::GetLastDescriptor`]

Returns the newest element's descriptor (the tail), or NULL if the list is empty.

### [`CCircularMemoryList::GetData`]

Returns the element's bytes for its descriptor: the address miDescriptorSize after it.  NULL gives NULL.

### [`CCircularMemoryList::GetDescriptorNoRemap`]

Returns the descriptor for an element's bytes: the address miDescriptorSize before them.  NULL gives NULL.  It
doesn't check that pvData is an element.

### [`CCircularMemoryList::GetCache`]

Returns mpvCache, the first byte after the block's header.

### [`CCircularMemoryList::CanCache`]

Whether an element of uiDataSize bytes and its descriptor fit in the elements' bytes at all, with nothing else in
the list.

### [`CCircularMemoryList::MapFromZeroBasedToCacheBased`]

Turns a link's value into the descriptor's address: adds mpvCache and takes off the one.  NULL gives NULL.  The
overload with pvCache does it for another block's first element byte, and doesn't check for NULL.

### [`CCircularMemoryList::MapFromCacheBasedToZeroBased`]

Turns a descriptor's address into the value a link holds: its offset from mpvCache plus one.  NULL gives NULL.  The
overload with pvCache does it for another block's first element byte, and doesn't check for NULL;
RemapDifferentMemory uses it while it writes the new block's links.

### [`CCircularMemoryList::SetEndsForPostAllocate`]

Links a new element in where the oldest elements were.  [`CMemoryCache::PostAllocate`] calls it when the new
element lies over some elements but not all.  It makes the new descriptor the tail, after the element that was the
tail, and makes the element after psLastOverlap the head, so the overlapped elements are no longer in the list.

- `psCacheBasedDescriptor`: the new element's descriptor.
- `psFirstOverlap`: the first element being evicted, which is the head.
- `psLastOverlap`: the last element being evicted; it must not be the tail, or an error is logged and
  nothing is changed.

### [`CCircularMemoryList::IsFirst`]

Whether psCacheBasedDescriptor is the head.  NULL is the head of an empty list, and of one with no block.

### [`CCircularMemoryList::IsLast`]

Whether psCacheBasedDescriptor is the tail.  NULL is the tail of an empty list, and of one with no block.

### [`CCircularMemoryList::FindOverlapping`]

Adds to pasOverlappingCacheDescriptors each element in the way of uiNewSize bytes at psCachedBasedNew.  It walks from
the head and stops at the first element that isn't in the way, or when it comes back to the head: a new element goes
after the tail or at the block's start, so what is in its way is the oldest elements in a row.

An element is in the way if the new bytes would lie over it.  When the new element goes at the block's start and the
tail is below the head, the elements from the head to the block's end are in the way too.  They are older than the ones
at the start that the new element lies over, so they leave first.

[`CMemoryCache::PreAllocate`] calls it to find what to evict.

- Returns: how many elements are in the way.  The list has fewer if there was no memory for some of them, which the
  caller sees by comparing the two.
