## [`CMallocators`]

The mallocators by name, so that a file can say which one a collection had.  A collection that is written to a file
writes its [`CMallocator`] first ([`WriteMallocator`]) and, when it is read, asks for it back ([`ReadMallocator`])
before it allocates anything: both go to the one global CMallocators, [`gcMallocators`].  A global mallocator comes
back as the same object.  A local one ([`CLocalMallocator`]) comes back as a new object with the same settings.

How it is driven:

- [`MemoryInit`] calls Init, which registers the null, system and global memory allocators.  A program that mustn't
  link the global memory calls InitSystem instead, which leaves that one out; the HCP65's kernal does.
- [`LocalMallocatorsInit`] adds the local mallocators a file may name, the free list, memory and scratch pad
  allocators, and puts each one's constructor in [`gcConstructors`].  A program that reads a file naming one calls
  it after [`MemoryInit`].
- Read and Write are then called once for each collection read or written.
- [`MemoryKill`] calls Kill.

Two maps hold the registrations: class name to mallocator, and short name to class name.  A file holds the short
name ([`CMallocator::ShortName`]), written as [`CFileWriter::WriteString`] writes a string, and after it a local
mallocator's settings.

Not every mallocator is registered.  [`gcSlabAllocator`], [`CReuseAllocator`], [`CCountingAllocator`] and
[`CTrackingAllocator`] aren't, nor is [`CDataMemoryAllocator`]: Write writes a short name for a collection that
uses one of them, and Read then fails to find it.  The counting and tracking allocators give the class name of the
mallocator they wrap as their own short name, so what Write writes for them is not a name Read looks up unless the
wrapped mallocator is a local one.

### [`CMallocators::mmszClasses`]

The registered mallocators by class name.  Add puts one in and Read looks one up.  The map is case sensitive and
doesn't overwrite.

### [`CMallocators::mmShortNames`]

Each registered mallocator's class name by its short name.  Add puts one in and Read looks one up.

### [`CMallocators::mbInitialised`]

Whether InitSystem has run and Kill hasn't since.  Read and Write refuse to work while it is false.  It is only an
answer for a CMallocators whose memory started as zeros, as the global one's does.

### [`CMallocators::Init`]

Initialises the maps and registers the null and system allocators (InitSystem), then registers
[`gcMemoryAllocator`], the global memory's.

### [`CMallocators::InitSystem`]

Initialises the two maps, registers [`gcNullAllocator`] and [`gcSystemAllocator`], and marks the registry
initialised.  It leaves [`gcMemoryAllocator`] out, so a program that only reads files whose collections use the
system allocator doesn't link the global memory.

### [`CMallocators::Kill`]

Marks the registry not initialised and frees the two maps.  It doesn't kill the mallocators, which aren't its own.

### [`CMallocators::Add`]

Registers pcMalloc: its class name against the mallocator, and its short name against its class name.

- Returns: false, with an error logged, if a mallocator of that class name is registered already.

### [`CMallocators::Read`]

Reads a mallocator's short name from pcFileReader and returns the mallocator registered under it.  For a global
mallocator that is the registered object.  For a local one it makes a new object of the class with
[`CConstructors::Construct`], which allocates it with the host's `#!text malloc`, and calls its
[`CLocalMallocator::Read`] to initialise it from the settings that follow the name.

The new object is the caller's to kill and free.  [`CIndexTreeConfig::Read`] takes it over; the arrays, lists,
maps and trees that read their mallocator here keep the pointer only, and their Kill doesn't free it.  When the
settings can't be read the new object isn't freed.

This is a bug: a name of 1024 characters or more is logged as too long and then read all the same, into a buffer
of 1024 characters on the stack.  A file that isn't a collection's, or a damaged one, overruns it.

- Returns: NULL, with an error logged, if the registry isn't initialised, the name can't be read or isn't
  registered, or a local mallocator can't be made or read.

### [`CMallocators::Write`]

Writes pcMalloc's short name to pcFileWriter and, if pcMalloc says it is local, its settings
([`CLocalMallocator::Write`]).  It doesn't check that pcMalloc is registered, so it can write a name that Read
won't find.

It casts a mallocator whose [`CMallocator::IsLocal`] is true to a [`CLocalMallocator`].  A
[`CReuseAllocator`] says true, and so does a [`CCountingAllocator`] or [`CTrackingAllocator`] over a local
mallocator, and none of them is one: writing a collection that uses one of these calls through the wrong class.

- Returns: false if the registry isn't initialised, pcMalloc is NULL, or the name or the settings can't be
  written.

### [`CMallocators::IsInitialised`]

Whether the registry is initialised, logging an error that says to call [`MemoryInit`] when it isn't.
