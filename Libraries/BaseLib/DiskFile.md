## [`CDiskFile`]

A file on disk, by its name, as a CAbstractFile.  It keeps the file's name and the operating system's handle for it,
and passes each call of [`CAbstractFile`] straight to the operating system: nothing is buffered here (a
[`CBufferedFile`] over it does that).  It is given to a [`CFileBasic`], which code reads and writes it through.

The helper [`DiskFile`], declared in this header, allocates one with [`NewMalloc`], initialises it with a name and
sets mbBasicFileMustFree, so `cFile.Init(DiskFile(szName))` gives a CFileBasic that kills and frees the disk file in
its own Kill.  One that is a local variable or a member is initialised with Init and killed by its owner.

The class has one source for each platform, and only the handle differs between them:

- [`DiskFile_Linux.cpp`] keeps a file descriptor and calls `#!text open`, `#!text read`, `#!text write`,
  `#!text lseek` and their like, with 64 bit offsets.
- [`DiskFile_Windows.cpp`] keeps a `#!text HANDLE` from `#!text CreateFile`.
- [`DiskFile_65C64.cpp`], for programs built with Libc65, keeps a handle of Libc65's host file device
  (`#!text HostOpen`, `#!text HostRead`).

How Open treats each [`EFileMode`]:

| Mode | Reads | Writes | A file that isn't there | A file that is |
|---|---|---|---|---|
| [`EFM_Read`] | yes | no | fails | kept |
| [`EFM_Read_Create`] | yes | no | is made empty | kept |
| [`EFM_Write_Create`] | no | yes | is made | kept |
| [`EFM_ReadWrite`] | yes | yes | fails | kept |
| [`EFM_ReadWrite_Create`] | yes | yes | is made | kept |
| [`EFM_Write_Replace`] | no | yes | is made | emptied |

Two traps:

- Read and Write return 0 when the element size is 0.  [`CFileReader::ReadData`] and [`CFileWriter::WriteData`]
  take 0 elements as a failure, so reading or writing no bytes fails on a disk file, where it succeeds on a
  [`CMemoryFile`].  [`CNaiveFile::Write`] and [`CTextFile::Write`] of an empty file return false for this reason,
  having made the file.
- The Windows source passes only the low 32 bits of a position to `#!text SetFilePointer` and reads only the low
  32 bits of the length (`#!text GetFileSize`), so Seek, Tell, Size and Truncate are wrong for a file past 4GB there.
  The Linux source uses all 64 bits.
- Under the HCP65's kernal a position is 32 bits, as a FAT file's is: Seek refuses a position past 4GB and leaves
  the file where it was, and Truncate refuses a size past 4GB.

### [`CDiskFile::mauiFile`]

The operating system's handle for the open file, kept as 8 bytes so that this header needs no platform header: a
file descriptor on Linux (-1 when the file isn't open), a `#!text HANDLE` on Windows (`#!text INVALID_HANDLE_VALUE`
when it isn't), a host handle under Libc65 (0 when it isn't).  SetFile, IsFile and GetFile copy it in, compare it and
hand it out; each platform's source wraps those in functions of its own type.

### [`CDiskFile::mszFilename`]

The file's name, as Init was given it: Open opens it, Delete deletes it and GetFilename returns it.  Kill frees it.

### [`CDiskFile::Init`]

Initialises the file with its name and no handle, so it isn't open.  It copies szFilename, given as a string or as
a [`CChars`], and doesn't touch the disk.

### [`CDiskFile::Kill`]

Closes the file if it is still open, so the operating system's handle is released, then frees the name.  A
[`CFileBasic`] over it logs an error for a file still open before it gets here ([`CFileBasic::Kill`]).

### [`CDiskFile::Open`]

Opens the named file as eMode says (the table in the class's text), closing it first if it is open already.  The
Create modes keep what the file holds, so writing less than it held leaves the rest; a file written whole is opened
with [`EFM_Write_Replace`].

On Linux a file that is made gets the permissions 0666 less the process's mask.  On Windows a file open for reading
or for writing only can be opened by others for reading, and one open for both for reading and writing; on Linux
nothing stops another open.

- Returns: false if the operating system couldn't open it, or eMode is none of the six modes; the file is then not
  open.

### [`CDiskFile::Close`]

Closes the operating system's handle and forgets it.

- Returns: false if the file wasn't open, or the operating system couldn't close it (the handle is then kept).

### [`CDiskFile::Read`]

Reads iSize times iCount bytes into pvBuffer with one call to the operating system, from the file's position.  On
Windows a read of more than 4GB is cut down to a whole number of elements below that.

- Returns: how many whole elements were read: the bytes read divided by iSize, so bytes of a last, partial element
  are read and not counted.  0 if the file isn't open, iSize is 0 or the read failed.

### [`CDiskFile::Seek`]

Moves the file's position to iOffset bytes from the start, the position now or the end, as eSeekOrigin says.  A
position past the end is allowed, as the operating system allows it; a [`CMemoryFile`] stops at its end instead.

- Returns: false if the file isn't open or the operating system refused, as it does a position before the start.

### [`CDiskFile::Write`]

Writes iSize times iCount bytes from pvBuffer with one call to the operating system, at the file's position.  On
Windows a write of more than 4GB is cut down to a whole number of elements below that.

- Returns: how many whole elements were written; 0 if the file isn't open, iSize or iCount is 0, or the write failed.

### [`CDiskFile::Tell`]

Returns the file's position in bytes from its start, asked of the operating system; 0 if the file isn't open or the
operating system couldn't say.

### [`CDiskFile::IsOpen`]

Whether the file is open: whether it holds a handle.

### [`CDiskFile::Size`]

Returns the file's length in bytes, asked of the operating system each time; 0 if the file isn't open.

### [`CDiskFile::Truncate`]

Sets the file's length to iSize bytes, and leaves the position at the new end: it seeks to iSize first and then
sets the length there, which is what the Windows call does, and the other two sources do the same.  A length past
the end makes the file longer.

- Returns: false if the file isn't open or the operating system refused.

### [`CDiskFile::Flush`]

Asks the operating system to put the file's written bytes on the disk (`#!text fsync` on Linux,
`#!text FlushFileBuffers` on Windows, `#!text HostFlush` under Libc65).

- Returns: false if the operating system failed; true for a file that isn't open.

### [`CDiskFile::Delete`]

Deletes the named file from the disk ([`CFileUtil::Delete`]).  The file must be closed first.

- Returns: false if the file is open or couldn't be deleted.

### [`CDiskFile::GetFilename`]

Returns the name Init was given, or NULL if it was empty.

### [`CDiskFile::Lock`]

Locks the open file until it is closed or the program ends, however it ends.  It keeps out only others that call Lock:
another program, or another CDiskFile of the same file in this one.  It never waits, and nothing is written.

- [`DiskFile_Linux.cpp`] uses `#!text flock`.  It also has the descriptor closed in any program this one starts
  (`#!text FD_CLOEXEC`), which would otherwise keep the lock after this one ended.  Such a program has the lock too
  for an instant as it starts, so Close lets go of it (`#!text LOCK_UN`) and not only of the descriptor.
- [`DiskFile_Windows.cpp`] locks the file's first byte (`#!text LockFile`), so another program can't read that byte.
- [`DiskFile_65C64.cpp`] does nothing: the HCP65's kernal lets nothing else open a file that is open for writing, so
  there the second Open fails.  In the simulator nothing does.

- Returns: false if the file isn't open or something else has it locked.

### [`CDiskFile::SetFile`]

Copies uiSize bytes at pvFile into mauiFile: the platform's source gives it its handle this way.  It does nothing if
uiSize is more than 8.

### [`CDiskFile::IsFile`]

Whether the first uiSize bytes of mauiFile are the same as those at pvFile: the platform's source asks whether the
handle is its "no file" value this way.

- Returns: false if they differ, or uiSize is more than 8.

### [`CDiskFile::GetFile`]

Returns a pointer to mauiFile, from which the platform's source copies its handle out.
