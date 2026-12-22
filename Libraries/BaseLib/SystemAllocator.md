## [`CSystemAllocator`]

The default mallocator of every collection, over the platform's allocator.  There is one, [`gcSystemAllocator`]:
a collection initialised without a [`CMallocator`] uses it, and [`CMallocators::InitSystem`] registers it under
the short name "Sys".  It adds nothing to an allocation; where the memory comes from is chosen when
[`SystemAllocator.cpp`] is compiled:

- On the hosts, [`gcThreadMallocator`] ([`CThreadMallocator`]), which gives each thread a heap of its own.
- On the 65C64 and the W65C816, Libc65's `#!text malloc32`, `#!text realloc32` and `#!text free`.  Their sizes
  are 32 bits, so an allocation on the W65C816 can be more than a 64KB bank.
- The host's `#!text malloc` in an AddressSanitizer build, because it and LeakSanitizer see `#!text malloc`'s
  blocks and none of the thread mallocator's; and wherever `SYSTEM_ALLOCATOR_USES_MALLOC` is defined (CMake's
  `BASELIB_MALLOC` option), to run under valgrind.

On the hosts the two sources mustn't be mixed: memory from `#!text malloc` isn't the thread mallocator's, and
[`CThreadMallocator::Free`] logs and leaks a pointer it can tell isn't its own.

It is as safe between threads as the allocator under it; it has no fields of its own.

### [`CSystemAllocator::Kill`]

Does nothing: the memory under it lasts as long as the program.

### [`CSystemAllocator::Malloc`]

Returns uiSize bytes from the platform's allocator, or NULL if it has none.  In a debug build it first writes a
line through [`DebugAllocatorTooLarge`] and breaks if uiSize is more than [`guiMaxDebugAllocatorSize`].

### [`CSystemAllocator::Realloc`]

Returns pv's allocation changed to iMemSize bytes by the platform's allocator, which says what happens to pv when
it can't; the thread mallocator leaves it as it was and returns NULL.  In a debug build it first checks iMemSize
against [`guiMaxDebugAllocatorSize`] as Malloc does.

### [`CSystemAllocator::Free`]

Frees pv with the platform's allocator.

- Returns: true; false for a NULL pv, which is left alone.

### [`CSystemAllocator::IsLocal`]

Returns false: the one system allocator is global.

### [`CSystemAllocator::SizeOffset`]

Returns 0: it keeps no header of its own before an allocation.

### [`CSystemAllocator::ShortName`]

Returns "Sys", the name a file names it by.
