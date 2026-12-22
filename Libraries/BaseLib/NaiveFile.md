## [`CNaiveFile`]

A file read whole into memory, as bytes.  It is the short way to load a small file: Init, Read with a name, then Get
and Size for the bytes and how many there are, then Kill.  SupportLib's readers of pictures, sounds and fonts start
this way, then parse the bytes, usually through a [`CMemoryFile`].  It also goes the other way: Set copies bytes in
and Write writes them as a file.

The buffer is the object's own, allocated with `#!text malloc`: Read and Set allocate it, and Kill frees it.  It is
exactly the file's bytes, with no terminating zero added: [`CTextFile`] is the class for a file read as text.  The
whole file is in memory at once, so it is not for a file that might not fit.

The free function [`CompareFileToMemory`] reads a file with one and compares it with a block of memory.

Its traps:

- Read doesn't free the buffer the object already holds.  A second Read, or a Read after Init(pvMem, iSize) or Set,
  leaks it.  This is a bug.
- Write of an object with no bytes returns false, though it has made the empty file.
- Compare's result for blocks of different lengths has the opposite sense to its result for blocks of the same
  length.

### [`CNaiveFile::mszFilename`]

The name of the file last read or written by name.  Read(szFilename) and Write set it; nothing reads it.

### [`CNaiveFile::mpvMem`]

The bytes, in a block the object allocated, or NULL when it has none: before a Read or Set, after a Read that
failed, and after reading an empty file.

### [`CNaiveFile::miSize`]

How many bytes mpvMem holds; 0 when it holds none.

### [`CNaiveFile::CNaiveFile`]

Sets the object to hold no bytes and no name, so that an object declared and never initialised can still be asked
its size.  Init is still to be called before it is used.

### [`CNaiveFile::Init`]

Initialises the object with no bytes and no name.  Init(pvMem, iSize) then copies iSize bytes from pvMem into a block
of its own, as Set does.

- Returns: the object itself, so a call can be chained on it.

### [`CNaiveFile::Kill`]

Frees the bytes and the name (KillExceptBuffer).

### [`CNaiveFile::KillExceptBuffer`]

Sets the size to 0 and frees the name, without touching the bytes or the pointer to them.  Kill calls it after it
has freed the bytes; nothing else does.

### [`CNaiveFile::Read`]

Reads a whole file into a new block.  Read(szFilename) remembers the name and reads the disk file of that name.
Read(pcAbstractFile) opens the file it is given, which must be closed, takes its size, allocates that many bytes,
reads them all, closes the file, and kills and frees it if it is marked for that ([`CFileBasic::Kill`]).

It sets the pointer to NULL before it allocates, without freeing what the object held: this is the leak the class's
text tells of.  A file of no bytes is read as no block: Get then returns NULL and Size 0, and Read returns true.

- Returns: false if the name or the file is NULL, the file couldn't be opened, its size doesn't fit in memory, the
  block couldn't be allocated, or not every byte could be read.  The object then holds no bytes.

### [`CNaiveFile::Write`]

Writes the bytes to the disk file szFilename, replacing it, and remembers the name.

It writes with one [`CFileWriter::WriteData`], which fails on a disk file for no bytes: an object that holds none
makes an empty file and returns false.

- Returns: false if szFilename is NULL, or the file couldn't be opened, written or closed.

### [`CNaiveFile::Get`]

Returns the bytes: Get() the start of the block, and Get(iOffset) the address iOffset bytes into it, which isn't
checked against the size.  The block is the object's, until the next Read, Set or Kill.

- Returns: NULL from Get() if the object holds no bytes.

### [`CNaiveFile::Set`]

Frees the bytes the object holds, allocates iSize bytes and copies them from pvMem.  It doesn't check that the block
could be allocated.

### [`CNaiveFile::Size`]

How many bytes the object holds.

### [`CNaiveFile::Length`]

How many bytes the object holds, as Size, for a caller that has a const object.

### [`CNaiveFile::Compare`]

Compares the object's bytes with the iSize bytes at pvOther.  [`CompareFileToMemory`] and the tests call it, and
they only ask whether it is 0.

The sign means two things.  For the same length it is `#!text memcmp` of the object's bytes against the other's:
negative if the object's come first.  For different lengths it is -1 if the other block is shorter and 1 if it is
longer, which is the other way round.  The length it gives `#!text memcmp` is narrowed to an `int`.

- Returns: 0 if the lengths and the bytes are the same; -1 too if just one of the two blocks is NULL.
