## [`CLocalMallocator`]

A mallocator owned by what uses it, whose settings are written and read.  A global [`CMallocator`] is one object
that a file names; a local one is made for the collection that uses it, so a file has to hold what it was
initialised with, and reading the file makes a new one.  [`CFreeListAllocator`], [`CMemoryAllocator`],
[`CDataMemoryAllocator`] and [`CScratchPadAllocator`] are the local mallocators.

How it is written and read:

- [`CMallocators::Write`] writes the mallocator's ShortName and then calls Write, which writes the settings.
- [`CMallocators::Read`] reads the name, finds the class registered under it, makes a new object of that class
  with [`CConstructors::Construct`] and calls Read on it.  Read must initialise the object: nothing calls Init
  first.

So a local mallocator's class has to be registered in both [`gcConstructors`] and [`gcMallocators`] before a file
that names it is read; [`LocalMallocatorsInit`] registers the free list, memory and scratch pad allocators.  Only
the settings travel: the memory the mallocator had handed out isn't written, and the collection that used it writes
its own elements.

### [`CLocalMallocator::Kill`]

Declared again as pure, so each local mallocator must write its own Kill to free what it holds.

### [`CLocalMallocator::IsLocal`]

Returns true: [`CMallocators`] writes and reads this mallocator's settings.

### [`CLocalMallocator::Read`]

Initialises the mallocator from the settings its class's Write wrote, read from pcFileReader; each local
mallocator writes its own.  It is called on a new object that hasn't been initialised.  One that fails must leave
nothing to kill: [`CMallocators::Read`] then only frees the object.

- Returns: false if the settings couldn't be read.

### [`CLocalMallocator::Write`]

Writes the settings the mallocator was initialised with to pcFileWriter; each local mallocator writes its own.

- Returns: false if they couldn't be written.

### [`CLocalMallocator::ShortName`]

Returns the class name: a local mallocator is named in a file by its class.
