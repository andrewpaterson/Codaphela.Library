## [`CTrackingAllocator`]

A mallocator that allocates through another and keeps a list of the pointers not yet freed.  It is given a mallocator
when it is initialised, passes every Malloc, Realloc and Free on to it, and keeps the pointers that are allocated now in
a sorted array.  AllocatedCount says how many there are: a test allocates through one and checks for 0 at its end, which
finds a leak.  Only tests use it.

It can say how many allocations are outstanding and not which: the array is protected and no function returns its
pointers.  The array is ordered by address ([`ComparePtrPtr`]), refuses a pointer it has already, and takes its own
memory from [`gcSystemAllocator`], not from the mallocator that is tracked.

Like [`CCountingAllocator`] it names itself as the mallocator it wraps (ClassName, ClassSize, IsLocal, ShortName),
which the header's comments say looks wrong.  It has no lock.

### [`CTrackingAllocator::mpcAlloc`]

The mallocator that is tracked, which every allocation comes from.  Init sets it and Kill sets it to NULL; the
tracking allocator doesn't own it.

### [`CTrackingAllocator::mapv`]

The pointers allocated and not freed, ordered by address.  Malloc and Realloc add to it; Realloc and Free take
out of it.

### [`CTrackingAllocator::Init`]

Sets the mallocator to track to pcAlloc and initialises the array of pointers, empty.

### [`CTrackingAllocator::Kill`]

Frees the array of pointers and forgets the tracked mallocator.  It frees none of the allocations still in the
array, and doesn't kill the tracked mallocator.

### [`CTrackingAllocator::AllocatedCount`]

How many pointers are in the array: the allocations made through this allocator and not freed through it.

### [`CTrackingAllocator::Malloc`]

Allocates uiSize bytes from the tracked mallocator and adds the pointer to the array, unless it is NULL.

- Returns: what the tracked mallocator returned.

### [`CTrackingAllocator::Realloc`]

Changes pv's allocation to uiSize bytes through the tracked mallocator's Realloc.  If the pointer it gets back
differs from pv it takes pv out of the array and puts the new pointer in.

When the tracked mallocator returns NULL for a size that isn't 0, the allocation couldn't be grown and pv stays in the
array.  For a size of 0 it was freed, and pv is taken out.

- Returns: what the tracked mallocator returned.

### [`CTrackingAllocator::Free`]

Frees pv with the tracked mallocator's Free and, if that returned true, takes pv out of the array.

- Returns: false if the tracked mallocator's Free returned false, or if pv wasn't in the array; it has been freed
  all the same in the second case.

### [`CTrackingAllocator::ClassName`]

Returns the tracked mallocator's class name, not "CTrackingAllocator".

### [`CTrackingAllocator::ClassSize`]

Returns the tracked mallocator's class size, not this class's.

### [`CTrackingAllocator::IsLocal`]

Returns whether the tracked mallocator is local.  A tracking allocator isn't a [`CLocalMallocator`] itself, so one
that says it is local mustn't be cast to one.

### [`CTrackingAllocator::Write`]

Has the tracked mallocator write its settings.

- Returns: what the tracked mallocator returned.

### [`CTrackingAllocator::SizeOffset`]

Returns the tracked mallocator's [`CMallocator::SizeOffset`]: the memory it returns is that mallocator's own, so
a [`CCountingAllocator`] can count through it.

### [`CTrackingAllocator::ShortName`]

Returns the tracked mallocator's short name, which [`CMallocators::Write`] writes and [`CMallocators::Read`] finds
that mallocator by.
