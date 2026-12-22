## [`CTrackingAllocator`]

A mallocator that keeps each pointer allocated through another until freed.  It is given a mallocator when it is
initialised, passes every Malloc, Realloc and Free on to it, and keeps the pointers that are allocated now in a
sorted array.  AllocatedCount says how many there are: a test allocates through one and checks for 0 at its end,
which finds a leak.  Only tests use it.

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

Allocates uiSize bytes from the tracked mallocator and adds the pointer to the array.  It adds the pointer
whatever it is: a Malloc that failed puts NULL in the array, which then counts as one allocation.

- Returns: what the tracked mallocator returned.

### [`CTrackingAllocator::Realloc`]

Changes pv's allocation to uiSize bytes through the tracked mallocator's Realloc.  If the pointer it gets back
differs from pv it takes pv out of the array, and it adds the new pointer either way; one that didn't move is
there already and isn't added twice.

When the tracked mallocator returns NULL, pv is taken out and NULL put in, though a mallocator that leaves a
failed allocation in place still holds pv.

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

Returns whether the tracked mallocator is local.  This is a trap: a tracking allocator isn't a
[`CLocalMallocator`], and [`CMallocators::Write`] casts a mallocator that says it is local to one.

### [`CTrackingAllocator::SizeOffset`]

Returns the tracked mallocator's [`CMallocator::SizeOffset`]: the memory it returns is that mallocator's own, so
a [`CCountingAllocator`] can count through it.

### [`CTrackingAllocator::ShortName`]

Returns the tracked mallocator's class name (ClassName), which isn't that mallocator's short name unless it is a
local one.
