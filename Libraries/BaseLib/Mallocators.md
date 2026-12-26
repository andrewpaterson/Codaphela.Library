## [`CMallocators`]

The mallocators by name, so that a file can say which one a collection had.  A collection that is written to a file
writes its [`CMallocator`] first ([`WriteMallocator`]) and, when it is read, asks for it back ([`ReadMallocator`])
before it allocates anything: both go to the one global CMallocators, [`gcMallocators`].  A global mallocator comes
back as the same object.  A local one ([`CLocalMallocator`]) comes back as a new object with the same settings, and with
it a [`CLifeInit`] that says it is to be killed and freed.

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

Not every mallocator is registered.  [`gcSlabAllocator`] and [`CDataMemoryAllocator`] aren't:
Write writes a short name for a collection that uses one of them, and Read then fails to find it.
[`CReuseAllocator`] isn't either, and Write fails for a collection that uses one.
[`CCountingAllocator`] and [`CTrackingAllocator`] aren't either, but give the short name of the mallocator they wrap as
their own, so Read returns that mallocator.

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

Reads a mallocator's short name from pcFileReader and returns the life of the mallocator registered under it.  For a
global mallocator that is the registered object, which is to be neither killed nor freed, as [`LifeLocal`] says.  For a
local one it makes a new object of the class with [`CConstructors::Construct`], which allocates it with the host's
`#!text malloc`, and calls its [`CLocalMallocator::Read`] to initialise it from the settings that follow the name.

The new object is to be killed and freed, as [`LifeAlloc`] says of one it makes.  Whoever the life is given to ends it,
after everything that allocated from the mallocator: [`CIndexTreeConfig::Read`] gives it to its tree, and an array,
list, map or tree gives it to whoever called its Read ([`ReadMallocator`]).  When the settings can't be read the new
object is freed here.

The name is read into 1,024 bytes on the stack, its ending 0 among them, so a longer one is refused, as is one that
has no ending 0.

- Returns: a life with no object ([`LifeNull`]), with an error logged, if the registry isn't initialised, the name can't
  be read, is refused or isn't registered, or a local mallocator can't be made or read.

### [`CMallocators::Write`]

Writes pcMalloc's short name to pcFileWriter and, if pcMalloc says it is local, its settings
([`CMallocator::Write`]).  It doesn't check that pcMalloc is registered, so it can write a name that Read
won't find.

The settings are written by [`CMallocator::Write`].  A [`CCountingAllocator`] or [`CTrackingAllocator`] has the one it
wraps write its own.  A [`CReuseAllocator`] can't be written, which is logged as an error.

- Returns: false if the registry isn't initialised, pcMalloc is NULL, or the name or the settings can't be
  written.

### [`CMallocators::IsInitialised`]

Whether the registry is initialised, logging an error that says to call [`MemoryInit`] when it isn't.
