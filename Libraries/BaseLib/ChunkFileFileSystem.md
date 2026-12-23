## [`SChunkFilenameIterator`]

Where CChunkFileFileSystem's walk of a chunk file's names has got to.  [`CChunkFileFileSystem::StartNameIteration`]
Inits it, [`CChunkFileFileSystem::IterateName`] moves it on and [`CChunkFileFileSystem::StopIteration`] Kills it; a
caller declares one and passes it to each.  [`CObjectSourceChunked::ReadNames`] lists a chunked object file's names
this way.

### [`SChunkFilenameIterator::szFullName`]

The path of the chunk the walk is in, each name after a '/', so it starts with one ("/new/age").  IterateName adds a
name as it begins a chunk and takes it off as it ends one.

### [`SChunkFilenameIterator::aiIndex`]

One number for each chunk the walk has begun, the file's own first: the index, among that chunk's chunks, of the one
the walk is in or comes to next.  IterateName adds a 0 as it begins a chunk, and takes the last off and adds one to
the one before as it ends one.

### [`SChunkFilenameIterator::bDone`]

Whether the walk has ended.  IterateName sets it when it has ended the file's own chunk, and returns NULL from then
on.

### [`SChunkFilenameIterator::szValue`]

The path IterateName returned last, without its leading '/' ("new/age/violet/Tempest").  IterateName returns its text,
so the path it returns lasts until it is called again.

### [`SChunkFilenameIterator::Init`]

Initialises the walk empty: no path, no chunk numbers, not ended.

### [`SChunkFilenameIterator::Kill`]

Frees the paths and the chunk numbers.

## [`CChunkFileFileSystem`]

A chunk file's chunks named by paths, as files are in directories.  A [`CChunkFile`] names its chunks one level at a
time, finding each by its index or its name among the chunks of the one begun.  This class names a chunk by its path,
"new/age/violet/Tempest": each name before the last is a chunk holding chunks (a container), and the last is the chunk
itself.  Its data are written and read with [`CFileIO`]'s typed calls (WriteString, ReadInt and the rest), which reach
the chunk begun through Write and Read.  It doesn't own the chunk file: the caller Inits and Kills it.

Writing.  [`CChunkFileFileSystem::WriteChunkBegin`] ends the containers left open by the last path that aren't on the
new one, begins the new path's containers that aren't open, then begins the chunk itself;
[`CChunkFileFileSystem::WriteChunkEnd`] ends it with its name.  The containers stay open, so chunks written one after
another into one container go into one chunk.  A container left and come back to later is written again, as a second
chunk with the same name: the test writes new/age/violet twice.  [`CChunkFileFileSystem::WriteClose`] ends the
containers still open.

Reading.  [`CChunkFileFileSystem::ReadChunkBegin`] keeps the containers the last read left open that are on the new
path, ends the others, and searches below them, trying every chunk with each name, since a name can repeat.  If the
chunk isn't there it searches the whole file.  [`CChunkFileFileSystem::ReadChunkEnd`] ends only the chunk, so reading
many chunks of one container reads its index once.

Names are compared differently writing and reading.  WriteChunkBegin matches the open containers case ignored, and the
container is named, when it is ended, with the spelling of the last path that kept it open.  Reading compares with
case, as the chunk file's names do.  So after writing "a/X" and then "A/Y", the container is named "A" and "a/X" can't
be read.

[`CChunkFileObjectWriter`] writes a chunked object file with one, [`CChunkFileObjectReader`] reads objects from one by
name, and [`CObjectSourceChunked`] lists the names.

### [`CChunkFileFileSystem::maszOpenChunkNames`]

The names of the open containers, outermost first: the path of the chunk last begun, less its last name.
WriteChunkBegin and ReadChunkBegin set it; ReadOpen and ReadClose empty it, and ReadOpenChunksEnd shortens it.
WriteClose ends the containers but leaves their names here.

### [`CChunkFileFileSystem::mszLastChunkName`]

The last name of the path WriteChunkBegin was given, which WriteChunkEnd names the chunk with and then frees.  Init
and _Init make it empty.  Kill doesn't free it.

### [`CChunkFileFileSystem::mpcChunkFile`]

The chunk file, which this doesn't own.  Init sets it and Kill clears it.

### [`CChunkFileFileSystem::_Init`]

Sets the fields empty, with no chunk file, without allocating anything.  [`CChunkFileObjectWriter::Init`] calls it
before its Begin calls Init.

### [`CChunkFileFileSystem::Init`]

Initialises the file system on pcChunkFile, with no open containers and no last name.  The chunk file must already be
initialised on its file ([`CChunkFile::Init`]).

### [`CChunkFileFileSystem::Kill`]

Frees the open containers' names and forgets the chunk file.  It doesn't close or Kill the chunk file.

### [`CChunkFileFileSystem::WriteOpen`]

Opens the chunk file for writing ([`CChunkFile::WriteOpen`]), which writes its header and begins the file's own
chunk.  With uiUserID, the header says what kind of chunk file it is ([`CChunkFile::GetUserID`]);
[`CChunkFileObjectWriter::Begin`] gives CHUNKED_OBJECT_FILE.

- Returns: false if the file couldn't be created or its header written.

### [`CChunkFileFileSystem::WriteChunkBegin`]

Begins a chunk.  With a path, it splits the path at each '/', keeps the last name for WriteChunkEnd, ends the open
containers past those the path shares with them (WriteUnmatchedChunkEnds), begins the path's containers past them
(WriteNewUnmatchedChunks), keeps the path's containers as the open ones, and begins the chunk.  Without a path
(protected), it begins a chunk in the chunk file ([`CChunkFile::WriteChunkBegin`]), unnamed until it is ended.

- Returns: false if ending or beginning a chunk failed.

### [`CChunkFileFileSystem::WriteChunkEnd`]

Ends the chunk the chunk file began last.  Without a name it ends the one WriteChunkBegin began, with the path's last
name, and frees that name.  With a name (protected) it ends it with szChunkName ([`CChunkFile::WriteChunkEnd`]), which
writes its header and adds it to its container's index.

- Returns: without a name, true always: it doesn't pass on whether the chunk file could end the chunk.  With a name,
  false if the chunk file couldn't.

### [`CChunkFileFileSystem::WriteClose`]

Ends the open containers, innermost first, then closes the chunk file ([`CChunkFile::WriteClose`]), which ends the
file's own chunk and writes the names and the header.  It doesn't empty the open containers' names.

- Returns: false if a step failed.  The chunk file fails if a chunk begun wasn't ended.

### [`CChunkFileFileSystem::ReadOpen`]

Empties the open containers and opens the chunk file for reading ([`CChunkFile::ReadOpen`]), which reads its header
and names and begins the file's own chunk.

- Returns: false if the file couldn't be opened or isn't a chunk file.

### [`CChunkFileFileSystem::ReadChunkBegin`]

Begins the chunk at a path for reading.  It keeps the open containers that are the path's first containers
(NumOpenOnPath), ends the rest (ReadOpenChunksEnd), and searches below the kept ones (ReadChunkBeginFrom); if the
chunk isn't there and some were kept, it ends them all and searches from the file's own chunk.  Found, the path's
containers become the open ones, and the chunk file is at the start of the chunk's data.

- Returns: false for a NULL or empty path, or one that names no chunk ("new/age/Duke", "CCC//XX/xx" and "/" in the
  test).

### [`CChunkFileFileSystem::ReadChunkEnd`]

Ends the chunk ReadChunkBegin began ([`CChunkFile::ReadChunkEnd`]), leaving its containers open for the next.

- Returns: false if only the containers, and the file's own chunk, are begun.

### [`CChunkFileFileSystem::ReadClose`]

Empties the open containers and closes the chunk file ([`CChunkFile::ReadClose`]), which frees the chunks still
begun.

- Returns: false if the file couldn't be closed.

### [`CChunkFileFileSystem::StartNameIteration`]

Ends every chunk begun for reading but the file's own, initialises psIter, and returns the first path (IterateName).
The chunk file must be open for reading.

- Returns: the first path, or NULL.

### [`CChunkFileFileSystem::IterateName`]

Returns the path of the next chunk that holds no chunks, in the order they were written; containers aren't returned.
It walks the chunks depth first, beginning each in turn ([`CChunkFile::ReadChunkBegin`]) and ending it as it leaves;
at the end it ends the file's own chunk too, which StopIteration begins again.

Two cases go wrong.  A chunk file with no chunks: the file's own chunk is taken for a chunk without chunks, and after
ending it IterateName reads the number of a chunk above it, which there isn't (a NULL pointer).  A chunk whose name
isn't among the file's names: it returns NULL as at the end, but the walk hasn't ended.

- Returns: the path, without a leading '/' (psIter's szValue, until the next call); NULL at the end.

### [`CChunkFileFileSystem::StopIteration`]

Frees psIter, and seeks the chunk file back to its first chunk, beginning the file's own chunk again
([`CChunkFile::SeekStart`]).  A walk stopped before IterateName returned NULL still has its chunks begun, and this
begins the file's own chunk again on top of them.

- Returns: false if the file's own chunk couldn't be begun.

### [`CChunkFileFileSystem::GetChunkFile`]

Returns the chunk file.  [`CChunkFileObjectReader::OpenChunk`] gives it to a [`CChunkFileFile`] to read the chunk
begun.

### [`CChunkFileFileSystem::FindChunkNamesMatching`]

How many of the first names in paszChunkNames are the names in paszOpenChunkNames, in order and case ignored, up to
the first that differs.  WriteChunkBegin calls it with the open containers and the new path's containers.

### [`CChunkFileFileSystem::WriteUnmatchedChunkEnds`]

Ends the open containers past the first iMatchingOpen, innermost first, each with its name.  It leaves their names in
the list: WriteChunkBegin replaces it after.

- Returns: false at the first that couldn't be ended.

### [`CChunkFileFileSystem::WriteNewUnmatchedChunks`]

Begins a chunk for each of the path's containers past the first iMatchingOpen.  Their names are given when they are
ended, from the open containers' names.

- Returns: false at the first that couldn't be begun.

### [`CChunkFileFileSystem::NumOpenOnPath`]

How many of the open containers are the path's first containers (every name but its last), in order and compared
with case.

### [`CChunkFileFileSystem::ReadOpenChunksEnd`]

Ends chunks begun for reading until only the file's own chunk and the first uiKeep containers are begun, and shortens
the open containers' names to uiKeep.

### [`CChunkFileFileSystem::ReadChunkBeginFrom`]

Searches for the chunk at a path below the uiDepth containers already begun on it, depth first.  At each level it
begins the first chunk with that level's name ([`CChunkFile::FindFirstChunkWithName`]) and goes down; when a level
has no more chunks with its name, it ends the chunk above and tries that level's next one
([`CChunkFile::FindNextChunkWithName`]).  It keeps a flag a level, in memory from malloc whose result it doesn't
check.

- Returns: true with every chunk on the path begun; false with only the first uiDepth begun.

### [`CChunkFileFileSystem::Write`]

Writes iCount items of iSize bytes to the chunk file, into the chunk begun.  CFileIO's typed writes call it.

- Returns: how many items were written.

### [`CChunkFileFileSystem::Read`]

Reads iCount items of iSize bytes from the chunk file, where it is.  CFileIO's typed reads call it.

- Returns: how many items were read.
