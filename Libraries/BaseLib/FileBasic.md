## [`CFileBasic`]

A CAbstractFile with CFileReader's and CFileWriter's typed reads and writes.  It is what code that reads or writes a
file holds: it is given a [`CAbstractFile`] (a [`CDiskFile`], a [`CMemoryFile`], or a file that wraps another),
passes Open, Close, Seek and the rest straight on to it, and, being a [`CFileIO`], has every typed read and write of
[`CFileReader`] and [`CFileWriter`] over that file's Read and Write.  A format's reader or writer is handed a
CFileBasic, or the [`CFileReader`] or [`CFileWriter`] that it is.  [`CChunkFile`] derives from it.

It is driven in this order: Init with the file, Open with a mode, the reads, writes and seeks, Close, then Kill.
Init doesn't open the file and Kill doesn't close it: Kill logs an error for a file left open.

Who frees the file is said by the file's own flag ([`CAbstractFile::mbBasicFileMustFree`]).  A file from a helper
([`DiskFile`], [`MemoryFile`], [`BufferedFile`] and their like) has it set, and Kill kills and frees that file, and
through it the files it wraps.  So `cFile.Init(BufferedFile(DiskFile(szName)))` needs only `cFile.Kill()`.  A file
that is a local variable or a member isn't marked, and its owner kills it after the CFileBasic.

It keeps nothing but the pointer: no position, no buffer and no mode.  Given NULL, which is what [`DiskFile`] and its
like return when there is no memory, it is a file that can't be opened: Open and Delete return false, IsOpen false,
GetFilename NULL, and Kill does nothing.  The other calls don't check the pointer: they are for a file that is open.

### [`CFileBasic::mpcFile`]

The file every call is passed on to.  Init sets it; Kill frees it if it is marked for that, and sets this to NULL.

### [`CFileBasic::Init`]

Sets the file to pcFile.  It doesn't open it or look at it.

### [`CFileBasic::Kill`]

Logs an error if the file is still open (it doesn't close it), kills and frees the file if it is marked
([`CAbstractFile::mbBasicFileMustFree`]), and forgets it.  What killing an open file does is the file's own: a
[`CDiskFile`] closes itself, and a [`CBufferedFile`] loses what its buffer hadn't written.

### [`CFileBasic::Open`]

Opens the file as eMode says ([`CAbstractFile::Open`]).

- Returns: false if the file couldn't be opened, or there is no file.

### [`CFileBasic::Close`]

Closes the file ([`CAbstractFile::Close`]).

- Returns: false if it wasn't open or couldn't be closed.

### [`CFileBasic::Seek`]

Moves the file's position ([`CAbstractFile::Seek`]).  Seek(iOffset, eOrigin) counts iOffset from the start, the
position now or the end; Seek(iOffset) counts it from the start.

- Returns: false if the file couldn't seek there.

### [`CFileBasic::Flush`]

Asks the file to pass on what it has buffered ([`CAbstractFile::Flush`]).

- Returns: false if that failed.

### [`CFileBasic::Delete`]

Deletes the file from where it is kept ([`CAbstractFile::Delete`]); a disk or memory file must be closed first.

- Returns: false if it wasn't deleted, or there is no file.

### [`CFileBasic::IsOpen`]

Whether the file is open; false when there is no file, as after Kill.

### [`CFileBasic::GetFileLength`]

Returns the file's length in bytes ([`CAbstractFile::Size`]).  Size returns the same.

### [`CFileBasic::GetFilePos`]

Returns the file's position, in bytes from its start ([`CAbstractFile::Tell`]).  Tell returns the same.

### [`CFileBasic::Tell`]

Returns the file's position, as GetFilePos does.

### [`CFileBasic::Size`]

Returns the file's length in bytes, as GetFileLength does.

### [`CFileBasic::Truncate`]

Sets the file's length to iSize bytes ([`CAbstractFile::Truncate`]).

- Returns: false if the length couldn't be set.

### [`CFileBasic::GetFilename`]

Returns the file's name, or NULL if it has none ([`CAbstractFile::GetFilename`]) or there is no file.

### [`CFileBasic::Write`]

Writes iCount elements of iSize bytes from pvSource to the file ([`CAbstractFile::Write`]).  It is the one function
all of [`CFileWriter`]'s typed writes are built on.  The header's comment says not to call it and to use
[`CFileWriter::WriteData`], which returns false unless every byte was written.

- Returns: how many whole elements were written.

### [`CFileBasic::Read`]

Reads up to iCount elements of iSize bytes from the file into pvDest ([`CAbstractFile::Read`]).  It is the one
function all of [`CFileReader`]'s typed reads are built on.  The header's comment says not to call it and to use
[`CFileReader::ReadData`], which returns false unless every byte was read; code that reads until the file ends,
as [`CCSVFile`] does, calls this one for the count.

- Returns: how many whole elements were read.
