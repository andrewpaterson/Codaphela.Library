## [`SCountingMemoryAllocation`]

The header a counting allocator puts before an allocation: its size.  [`CCountingAllocator::Malloc`] puts one in
front of each allocation when the mallocator it counts keeps no size of its own, so that
[`CCountingAllocator::Free`] knows how many bytes to take off its counts.  The memory the caller gets starts
straight after it.

When the counted mallocator does keep a header that starts with the size, the counting allocator reads that header
as one of these and adds none.

### [`SCountingMemoryAllocation::uiSize`]

How many bytes the caller asked for, without this header.

## [`CCountingAllocator`]

A mallocator that counts the bytes allocated through another mallocator.  It is given the mallocator to count when
it is initialised and passes every Malloc, Realloc and Free on to it, keeping two totals of what is allocated now:

- The user size: the bytes asked for.
- The system size: the user size and a header for each allocation.  It is an estimate, not what the counted
  mallocator takes: that one's rounding and its other book-keeping aren't in it.

To take an allocation off the totals when it is freed, it needs the allocation's size.  It asks the counted
mallocator's [`CMallocator::SizeOffset`]:

- 0 means that mallocator keeps no size.  The counting allocator asks it for one lsize more each time, writes the
  size there (an [`SCountingMemoryAllocation`]) and returns the memory after it.  So what it returns is one lsize
  past the counted mallocator's alignment.
- Anything else is how far before an allocation that mallocator's own header starts, the size its first field.  The
  counting allocator reads the size there and adds nothing.  [`CMemoryAllocator`], [`CGlobalMemoryAllocator`],
  [`CDataMemoryAllocator`] and [`CScratchPadAllocator`] are such mallocators.

[`CIndexTreeFile`] wraps its tree's mallocator in one, so it can tell how much memory its nodes take
([`CIndexTreeFile::GetUserMemorySize`], [`CIndexTreeFile::GetSystemMemorySize`]).  Tests use one to check that
everything a collection allocated was freed.

It names itself as the mallocator it counts: ClassName, ClassSize, IsLocal and ShortName all answer for that one.
So a collection that uses one is written with the counted mallocator, and read back with that and no counting.  The
header's comments say this looks wrong and that the class should use [`CONSTRUCTABLE`].

The totals are plain fields with no lock: one counting allocator isn't safe to use from two threads.

### [`CCountingAllocator::mpcAlloc`]

The mallocator that is counted, which every allocation comes from.  Init sets it and Kill sets it to NULL; the
counting allocator doesn't own it.

### [`CCountingAllocator::muiUserSize`]

The bytes allocated now, as they were asked for.  Malloc and Realloc add to it; Realloc and Free take off it.

### [`CCountingAllocator::muiSystemSize`]

The bytes allocated now with a header for each allocation: its own [`SCountingMemoryAllocation`], or the counted
mallocator's header when that one keeps the size.

### [`CCountingAllocator::Init`]

Sets the mallocator to count to pcAlloc and both totals to 0.

### [`CCountingAllocator::Kill`]

Sets both totals to 0 and forgets the counted mallocator.  It frees nothing: what is still allocated stays
allocated in the counted mallocator, which it doesn't kill either.

### [`CCountingAllocator::AllocatedUserSize`]

Returns the bytes allocated now, as they were asked for.  It is 0 when everything allocated through this was
freed through it.

### [`CCountingAllocator::AllocatedSystemSize`]

Returns the bytes allocated now with their headers.

### [`CCountingAllocator::Malloc`]

Allocates uiSize bytes from the counted mallocator and adds them to the totals.  When that mallocator keeps no
size it allocates one lsize more, writes uiSize there and returns the memory after it.

- Returns: the memory, or NULL, with the totals unchanged, if the counted mallocator returned NULL.

### [`CCountingAllocator::Realloc`]

Changes pv's allocation to uiSize bytes through the counted mallocator's Realloc, taking its old size off the
totals and adding the new.  A NULL pv has no old size and is passed on as NULL.

- Returns: the memory, which may have moved, or NULL, with the totals as they were, if the counted mallocator returned
  NULL.

### [`CCountingAllocator::Free`]

Takes pv's size off the totals and frees it with the counted mallocator's Free.  It doesn't check that pv came
from this allocator: the size is whatever is in front of it.

- Returns: what the counted mallocator's Free returned; false for a NULL pv.

### [`CCountingAllocator::ClassName`]

Returns the counted mallocator's class name, not "CCountingAllocator".

### [`CCountingAllocator::ClassSize`]

Returns the counted mallocator's class size, not this class's.

### [`CCountingAllocator::IsLocal`]

Returns whether the counted mallocator is local.  A counting allocator isn't a [`CLocalMallocator`] itself, so one
that says it is local mustn't be cast to one.

### [`CCountingAllocator::Write`]

Has the counted mallocator write its settings.

- Returns: what the counted mallocator returned.

### [`CCountingAllocator::SizeOffset`]

Returns how far before an allocation its size is: the counted mallocator's offset if it has one, else the size of
an [`SCountingMemoryAllocation`].  It is never 0, so a counting allocator can itself be counted.

### [`CCountingAllocator::ShortName`]

Returns the counted mallocator's short name, which [`CMallocators::Write`] writes and [`CMallocators::Read`] finds
that mallocator by.

### [`CCountingAllocator::GetSizes`]

Works out what an allocation of uiSize bytes asks the other mallocator for and what it is counted as.  A mallocator
that keeps the size before its data (SizeOffset isn't 0) is asked for uiSize bytes and counted with that offset; any
other is asked for a [`SCountingMemoryAllocation`] more, which holds the size.  Malloc and Realloc call it.

- `puiAllocSize`: set to the bytes to ask for.
- `puiSystemSize`: set to the bytes to count in muiSystemSize.
- Returns: the other mallocator's SizeOffset.
