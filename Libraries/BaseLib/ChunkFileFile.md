## [`CChunkFileFile`]

One chunk of a chunk file, read or written as a file of its own.  It is a [`CAbstractFile`] over the chunk that a
[`CChunkFile`] has begun when it is opened, so that a [`CFileBasic`], and any reader given one, can read a chunk's
data as if it were a whole file: positions count from the start of the chunk's data, and reading stops at its end.

[`CChunkFileObjectReader::OpenChunk`] is the one use outside the tests.  It begins the chunk by its path
([`CChunkFileFileSystem::ReadChunkBegin`]), Inits a CChunkFileFile on the chunk file, and opens a CFileBasic on it for
reading; [`CChunkFileObjectReader::CloseChunk`] closes and Kills the two and ends the chunk.

The chunk is the one begun when Open is called.  Open doesn't seek: it takes the chunk file's position, which
[`CChunkFile::ReadChunkBegin`] leaves at the start of the chunk's data, as the start.  A chunk that holds other chunks
has those inside its size, so reading it reads them too.

Writing passes the bytes on to the chunk file with no limit, and only seeking from the start, while reading, is done.
Flush, Delete and Truncate fail, and GetFilename has no name to give.

### [`CChunkFileFile::mpcChunkFile`]

The chunk file, which this doesn't own.  Init sets it and Kill clears it.

### [`CChunkFileFile::miChunkStart`]

Where the chunk's data starts in the chunk file ([`CChunkFile::ChunkStart`]), set by Open and cleared by Close.  Tell
and Seek count from it.

### [`CChunkFileFile::miChunkSize`]

The size of the chunk's data in bytes ([`CChunkFile::ChunkSize`]) when open for reading; -1 when open for writing, 0
when closed.  Read, Seek, Tell and Size keep reads within it.

### [`CChunkFileFile::mbEndOfFile`]

Whether a read or seek reached the chunk's end.  Init, Open, Close, Read and Seek set it, and nothing reads it.

### [`CChunkFileFile::mbWriteMode`]

Whether the file is open for writing.  Open sets it, and Close and Init clear it.  Write refuses without it.

### [`CChunkFileFile::mbReadMode`]

Whether the file is open for reading.  Open sets it, and Close and Init clear it.  Read and Seek refuse without it.

### [`CChunkFileFile::Init`]

Initialises the file, closed, on pcChunkFile.

### [`CChunkFileFile::Kill`]

Forgets the chunk file.  It doesn't close the file or end the chunk.

### [`CChunkFileFile::Open`]

Opens the chunk the chunk file has begun.  For reading it takes the chunk's start and size; for writing (create or
replace) it takes the chunk's start, with no size.  It doesn't clear the other mode, so opening for one after the
other without a Close leaves both set.

- Returns: true for [`EFM_Read`], [`EFM_Write_Create`] and [`EFM_Write_Replace`]; false for any other mode.

### [`CChunkFileFile::Close`]

Closes the file: clears its start, size and modes.  The chunk stays begun.

### [`CChunkFileFile::Read`]

Reads up to iCount items of iSize bytes from the chunk file, as many whole items as are left in the chunk.

- Returns: how many items the chunk file read; 0 if the file isn't open for reading.

### [`CChunkFileFile::Seek`]

Moves to iOffset bytes from the chunk's start, kept between the start and the end of the chunk.  Only
[`EFSO_SET`] while reading is done.

- Returns: what the chunk file's Seek returns; false for any other origin, or when not reading.

### [`CChunkFileFile::Write`]

Writes iCount items of iSize bytes to the chunk file where it is, with no limit.

- Returns: how many items the chunk file wrote; 0 (written as false) if the file isn't open for writing.

### [`CChunkFileFile::Tell`]

Returns the chunk file's position less the chunk's start: where the file is in the chunk.  While reading it is never
more than the chunk's size.  Closed, the start is 0, so it is the chunk file's own position.

### [`CChunkFileFile::IsOpen`]

Whether the file is open for reading or writing.

### [`CChunkFileFile::Truncate`]

Logs an error: a chunk file can't be truncated.

- Returns: false.

### [`CChunkFileFile::Size`]

Returns the chunk's size while reading, and otherwise Tell: how far into the chunk the chunk file is.

### [`CChunkFileFile::Flush`]

Does nothing.

- Returns: false.

### [`CChunkFileFile::Delete`]

Does nothing: a chunk can't be deleted.

- Returns: false.

### [`CChunkFileFile::GetFilename`]

Returns NULL: a chunk has no file name.
