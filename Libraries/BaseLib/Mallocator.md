## [`CMallocator`]

An allocator a collection is given: Malloc, Realloc and Free, with a name.  BaseLib's collections don't call the host's
`#!text malloc` for what they hold: an array, a list, a map or a tree is given a CMallocator when it is initialised,
keeps it in its [`CMalloc`] base, and allocates, grows and frees everything through it.  A collection given none uses
[`gcSystemAllocator`].  The arrays' sort ([`TimSort.h`]) is the exception: it takes its working memory from the host
itself.

There are two kinds, which IsLocal tells apart:

- A global mallocator is one object for the whole program: [`gcSystemAllocator`], [`gcNullAllocator`],
  [`gcSlabAllocator`], [`gcMemoryAllocator`].  A file names it by its ShortName and reading the file gives the same
  object back.  [`gcSlabAllocator`] isn't registered with [`CMallocators`], so a file that names it can't be read.
- A local mallocator ([`CLocalMallocator`]) is made as it is needed and belongs to what uses it, usually over a
  structure of its own such as a free list.  It can be written and read: only the settings it was initialised with, not
  the memory it handed out.

It is a [`CConstructable`] and a [`CKillable`], so each has a class name, a size and a Kill.  [`CMallocators`] keeps
the ones a file may name, by class name and by ShortName.

Sizes are lsize: 32 bits on the W65C816, where a size is 16 bits, so an allocation there can be more than a bank.
No function takes an alignment or tells an allocation's size; SizeOffset is the nearest to the second.  What Realloc
does with an allocation it can't grow isn't the same in every mallocator: each class's Realloc says.

[`Mallocator.h`] also declares a debugging limit and the functions that read and write a mallocator:

- [`InitAllocatorDebug`] sets [`guiMaxDebugAllocatorSize`], and [`KillAllocatorDebug`] sets it back to no limit.  In a
  debug build the system, null, free list, scratch pad, memory, data memory and global memory allocators' Malloc and
  Realloc write a line through [`DebugAllocatorTooLarge`] and break when asked for more than it, which catches a size
  that was never meant.  The test suites set it (TestBaseLib to 1MB).
- [`ReadMallocator`] and [`WriteMallocator`] call [`CMallocators::Read`] and [`CMallocators::Write`] on
  [`gcMallocators`].  They are declared here so that the collections' template headers needn't include
  [`GlobalMemory.h`], which would include them back.

[`ReadMallocator`] returns the mallocator, and sets its second argument to the mallocator's life ([`CLifeInit`]).  A
collection's Read passes on the one it was given, so whoever reads the collection holds the life, as whoever made the
mallocator that was written held that one's.  A global mallocator's life ends nothing; a local one's kills it and frees
it.  [Memory](../memory.md#a-collection-read-from-a-file) has an example.

- The life is ended last, after every collection that was given the mallocator.  Nothing ends it before.
- A Read that fails has ended the life itself, and leaves its caller one with no object, which does
  nothing when it is ended.
- With NULL for the life, which a collection's Read passes when it is given none, a local mallocator is refused: it is
  ended at once, an error is logged and NULL returned.  A global one is read as usual.
- Two collections written with one local mallocator are read with one each.

[`MallocLifeNull`] and [`MallocLifeFailed`] are for writing such a Read.  The first sets no life, for a Read that can
fail before it reads the mallocator, or that may not have one.  The second ends the life of a Read that fails after it,
and returns false.

### [`CMallocator::Malloc`]

Malloc(uiSize) allocates uiSize bytes; each mallocator writes its own.

Malloc(uiSize, pacDebugName) is for a caller that wants to label its allocation.  Here it sets *pacDebugName to
NULL, when pacDebugName isn't NULL, and returns Malloc(uiSize): the mallocator has nowhere to keep a label.
[`CMemoryAllocator`] overrides it to return the four characters in its allocation's header.
[`CConstructors::Construct`] and StandardLib's [`CUnknowns::Add`] call this form.

- `uiSize`: how many bytes.
- `pacDebugName`: where to put the address of the allocation's four label characters; may be NULL.
- Returns: the memory, or NULL if there is none.

### [`CMallocator::Realloc`]

Changes pv's allocation to uiSize bytes, keeping what is in it; each mallocator writes its own.  A
NULL pv is a Malloc, which is how an array asks for its first memory.

- Returns: the memory, which may have moved, or NULL.

### [`CMallocator::Free`]

Frees pv's allocation; each mallocator writes its own.

- `pv`: the allocation.  NULL frees nothing.
- Returns: whether anything was freed.

### [`CMallocator::FreeMultiple`]

Frees every pointer in pav, one Free each.  [`CMemoryAllocator`] and [`CDataMemoryAllocator`] override it to free
them together, which their memories do faster.  StandardLib's [`CUnknowns::RemoveInKill`] calls it to free many
objects at once.

- Returns: how many of them Free returned true for.

### [`CMallocator::IsLocal`]

Whether this is a local mallocator: one a file has the settings of, from which [`CMallocators::Read`] makes a new one.
A mallocator that wraps another answers for the one it wraps.

### [`CMallocator::Write`]

Writes the mallocator's settings to pcFileWriter, for [`CMallocators::Write`].  This one is for a mallocator with none
to write: it writes nothing.  [`CLocalMallocator::Write`] writes a local one's, and [`CCountingAllocator`] and
[`CTrackingAllocator`] have the mallocator they wrap write its own.

- Returns: true; false for a mallocator that says it is local and doesn't write its settings, as a
  [`CReuseAllocator`] does.

### [`CMallocator::SizeOffset`]

How many bytes before an allocation its header starts, for a mallocator that keeps a header before each allocation
whose first field is the allocation's size as an lsize; 0 for one that keeps none.  [`CCountingAllocator`] is the
only reader: it finds an allocation's size there instead of adding a header of its own.

### [`CMallocator::ShortName`]

Returns the name a file names this mallocator by ("Sys", "Nul", "GMA"; a local mallocator's is its class name).
[`CMallocators::Add`] records it against the class name and [`CMallocators::Write`] writes it.
