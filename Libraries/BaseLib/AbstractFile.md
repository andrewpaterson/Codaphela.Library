## [`CAbstractFile`]

A file to read and write: on disk, in memory or inside another file.  It is the interface every kind of file
implements, thirteen pure virtual functions and one field, and it holds no bytes itself.  The files:

- [`CDiskFile`] is a file of the operating system and [`CMemoryFile`] a file in memory.
- [`CBufferedFile`] and [`CMD5HashFile`] (a [`CHashFile`]) are given another file and are files themselves, so
  files stack.
- [`CChunkFileFile`] is a chunk of a chunk file, [`CPackFile`] a file of a pack file, [`CLogFile`] the Codabase's
  log over another file, and [`CFatAbstractFile`] a file of a FAT volume.
- [`CStdErrFile`] and [`CDebugOutputFile`] only write, for the logger.
- HCP65's kernal has one over the bytes of a driver or a program ([`CKernalBytesFile`]).

Code rarely calls one itself.  It gives the file to a [`CFileBasic`], which passes every call on and adds the typed
reads and writes; a wrapper file is given the file under it the same way.  The order is the derived class's own Init
(each has its own arguments, and calls Init here first), Open with a mode, the reads, writes and seeks, Close, then
Kill.

Read and Write take an element's size and a count, as `#!text fread` does, and return how many whole elements were
read or written.  A position or a length is a [`filePos`], a signed 64 bit count of bytes on every target.
[`EFileMode`] says how Open opens the file, and [`EFileSeekOrigin`] where a Seek's offset is from.

There is no call that asks whether the end of the file was reached: a Read that returns fewer elements than it was
asked for is how the end is told.  What a call does on a file that isn't open is each derived class's own: most
return false or 0.  Nothing here locks: a file is used from one thread at a time.

### [`CAbstractFile::mbBasicFileMustFree`]

Whether whatever holds this file must kill it and free it.  Init sets it false.  The helper functions that allocate
a file ([`DiskFile`], [`MemoryFile`], [`BufferedFile`], [`MD5HashFile`], [`LogFile`], [`StdErrFile`],
[`DebugOutputFile`], [`PackFile`]) set it true on the file they return.  [`CFileBasic::Kill`],
[`CBufferedFile::Kill`], [`CMD5HashFile::Kill`], [`CLogFile::Kill`] and the logger read it: a file so marked is
killed and freed with `#!text free` there ([`SafeKill`]), and one that isn't, a local variable or a member, is left
for its owner to kill.

A helper returns NULL if there is no memory for the file.  One that wraps another file then kills and frees that one,
if it is marked, and it returns NULL when it is given NULL.  So a [`CFileBasic`] made with
`BufferedFile(DiskFile(szName))` either has both files or has none, and doesn't open ([`CFileBasic::Open`]).

### [`CAbstractFile::Init`]

Sets mbBasicFileMustFree to false.  It isn't virtual: each derived class's Init calls it first, before the helper
that allocated the file, if one did, sets the flag.

### [`CAbstractFile::Kill`]

Frees what the file holds; each derived class says what that is.  Whether it closes a file left open is the derived
class's too: [`CDiskFile::Kill`] does, and [`CBufferedFile::Kill`] doesn't write what its buffer holds.

### [`CAbstractFile::Open`]

Opens the file for reading, writing or both, as eFileMode says: [`EFM_Read`], [`EFM_Read_Create`],
[`EFM_Write_Create`], [`EFM_ReadWrite`], [`EFM_ReadWrite_Create`] or [`EFM_Write_Replace`].  The Create modes make a
file that isn't there and keep what one that is there holds; [`EFM_Write_Replace`] empties it.  A [`CPackFile`] and a
[`CChunkFileFile`] take [`EFM_Write_Create`] as [`EFM_Write_Replace`]: what they write is always a new file.

- Returns: false if the file couldn't be opened.

### [`CAbstractFile::Close`]

Closes the file.

- Returns: false if it wasn't open or couldn't be closed.

### [`CAbstractFile::Read`]

Reads up to iCount elements of iSize bytes each into pvBuffer, from the file's position, and moves the position past
what it read.

- `pvBuffer`: room for iSize times iCount bytes.
- Returns: how many whole elements were read: fewer than iCount at the end of the file or when the read fails.

### [`CAbstractFile::Seek`]

Moves the file's position to iOffset bytes from eSeekOrigin: the start ([`EFSO_SET`]), the position now
([`EFSO_CURRENT`]) or the end ([`EFSO_END`]).  The comment on EFSO_END warns against using it, though the disk, memory
and FAT files all take it; a [`CChunkFileFile`] seeks only from the start.

- Returns: false if the file couldn't seek there.

### [`CAbstractFile::Write`]

Writes iCount elements of iSize bytes each from pvBuffer at the file's position, and moves the position past them.

- Returns: how many whole elements were written.

### [`CAbstractFile::Tell`]

Returns the file's position, in bytes from its start.

### [`CAbstractFile::IsOpen`]

Whether the file is open.

### [`CAbstractFile::Size`]

Returns the file's length in bytes.

### [`CAbstractFile::Truncate`]

Sets the file's length to iSize bytes.  Several files can't, and return false: among them [`CMD5HashFile`],
[`CChunkFileFile`], [`CPackFile`] and the files that only write.

- Returns: false if the length couldn't be set.

### [`CAbstractFile::Flush`]

Passes what the file has buffered on to where it is kept: a [`CDiskFile`] asks the operating system to put the file
on the disk, a [`CBufferedFile`] writes its buffer to the file under it.

- Returns: false if that failed.

### [`CAbstractFile::Delete`]

Deletes the file from where it is kept.  The disk and memory files refuse while they are open.

- Returns: false if the file wasn't deleted.

### [`CAbstractFile::GetFilename`]

Returns the file's name.  A file that has none returns NULL (a memory file) or an empty text (a FAT file), so a caller
tests for both.  It is pure virtual and also has a body here, which returns NULL; no derived class calls that body,
each returns its own answer.