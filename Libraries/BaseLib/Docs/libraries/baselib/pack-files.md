# Chunk and Pack Files

Two of BaseLib's formats keep many named things in one file.  A chunk file is a tree of named chunks, written in
one pass: it is for a program's own records, an object file or a scene.  A pack file is many files, each named by a
path, kept in one file: it is an archive.

Both are built on the file chain of the [Files](files.md) page, and both hand out their parts as files of that
chain.  This page also covers the tree of names a pack file keeps, the same tree made of a folder on disk
([`CFileSystem`]), and [`CFiles`], which finds a file by one path whether it is in a folder or in a pack file there.

## Chunk files

A [`CChunkFile`] is a [`CFileBasic`]: it is given a file to write to or read from, and has the typed reads and
writes.  StandardLib's object readers and writers, SupportLib's scene files and the assemblers' object files and
debug records are chunk files.

### The format

| Part | What it holds |
|---|---|
| The file's header ([`SChunkFileHeader`]) | A number its writer chose that says what kind of chunk file it is ([`CChunkFile::GetUserID`]), where the names are, an MD5 hash of the names, and a magic number ([`CHUNK_HEADER_MAGIC`]). |
| The file's own chunk | It starts straight after the header and holds every other chunk. |
| A chunk | A header ([`CChunkHeader`]), then its data.  The header has the number of the chunk's name, the size of its data, where its index is, an MD5 hash and the magic number. |
| A chunk's index | An entry for each chunk inside it ([`SChunkIndex`]): the number of its name, its size and where its data is.  It follows the chunk's data.  A chunk with only bytes in it has none. |
| The names | A map from each name to its number ([`chunkName`], 32 bits), after the file's own chunk. |

A chunk's data is bytes, chunks, or both.  Several chunks inside one chunk can have the same name.  A name is
written once, in the map, however many chunks have it.

The headers and the index are written as they are in memory.  Their padding is explicit fields, so every compiler
lays them out the same, the W65C816's too, and positions in the file are 64 bits on every target.

### Writing

1. [`CChunkFile::WriteOpen`] replaces the file, writes the header and begins the file's own chunk.
2. [`CChunkFile::WriteChunkBegin`] begins a chunk inside the one that is open.  The chunk's bytes are then written
   with the typed writes, or more chunks are begun inside it.
3. [`CChunkFile::WriteChunkEnd`] ends the chunk and gives it its name.  The name is given at the end, not at the
   start.
4. [`CChunkFile::WriteClose`] ends the file's own chunk, writes the names and writes the header again with where
   they are.  It logs an error if a chunk was begun and not ended.

The chunks that are open are a stack ([`CChunkStack`]), each with the index it is building.  The file is written
front to back except in two places: a chunk's header is written again when the chunk ends, once its size is known,
and so is the file's header when the file is closed.  So the file underneath must be able to seek.

### Reading

[`CChunkFile::ReadOpen`] reads the header, checks the magic number, reads the names and opens the file's own chunk.
From there a reader moves down and up the tree.

- [`CChunkFile::ReadChunkBegin`] opens a chunk inside the open one, by its name or by its place in the index.
  [`CChunkFile::ReadChunkEnd`] closes it.
- [`CChunkFile::FindFirstChunkWithName`] and [`CChunkFile::FindNextChunkWithName`] give the place of each chunk
  with a name, for chunks that share one.  [`CChunkFile::GetNumChunks`] is how many chunks the open one holds.
- A chunk's index is read when the chunk is opened.  [`CChunkFile::NumIndicesRead`] counts the indexes read, which
  the tests use to check that a container is read once for many chunks.

To find chunks by name, a [`CChunkIndex`] makes a copy of its entries sorted by name and then by place, the first
time it is searched, and searches that with a binary search.

### Hashes

[`CChunkFile::Init`] makes a file with no hashes: the hash fields are zeros.  [`CChunkFile::InitHashed`] puts a
[`CMD5HashFile`] between itself and the file it was given.

- Each chunk's header gets the hash of the bytes written straight into that chunk.  The chunks inside it aren't
  part of it: the hash's state is put aside when a chunk begins inside another and put back when it ends.
- The file's header gets the hash of the names.
- Nothing checks a hash when a file is read.  A chunk is rarely read from start to end, which is all a hash could
  check.  [`CChunkFile::GetMD5Hash`] gives the open chunk's hash to a caller that wants to.

### A chunk as a file

A [`CChunkFileFile`] is the open chunk as a [`CAbstractFile`], so code that reads or writes a file can be given one
chunk of a chunk file.  Opened to read, it ends where the chunk ends and seeks from the chunk's start.  Opened to
write, it passes writes to the chunk file.  It can't be truncated, flushed or deleted.

### Chunks named by paths

A [`CChunkFileFileSystem`] names chunks by paths, as files are named in folders: the chunk `Scene/Meshes/Wheel` is
the chunk `Wheel` in the chunk `Meshes` in the chunk `Scene`.  It is a [`CFileIO`], so the typed reads and writes
work on the chunk it has open.

**Writing.**  [`CChunkFileFileSystem::WriteChunkBegin`] takes a path.  It ends the open containers that aren't on
the path and begins those the path adds, then begins the chunk.  Chunks written one after another into the same
container therefore land in one container.  Going back to a container that was ended makes a second chunk with its
name.

**Reading.**  [`CChunkFileFileSystem::ReadChunkBegin`] opens the chunk at a path.  The containers of the last chunk
read are still open, and those that are on the way to the new one are kept, so reading many chunks from one
container reads its index once.  Since containers can share a name, it tries every chunk with each name on the path
until it finds the chunk, and if the chunk isn't under the containers that were kept, it searches again from the
top.

[`CChunkFileFileSystem::StartNameIteration`] and [`CChunkFileFileSystem::IterateName`] walk the whole tree and give
each chunk's path.

## Pack files

A [`CPackFiles`] is a pack file: it is given the file to keep everything in, and whether to write it or read it
([`EPackFileMode`]).  HCP65's assembler writes a library as one: each object file is written as a chunk file in
memory and copied into the pack.

### The format

| Part | What it holds |
|---|---|
| The header | A [`CFileHeader`] whose type is `PACKED FILE` and version `V1.0`. |
| A position | Where the first block of names is. |
| The files | Each file's bytes, one file after another in the order they were written. |
| A block of names | How many names it has, then for each file its path and where its bytes are and how many ([`CPackFileNode`]). |

The names are kept in memory as a tree, a [`CFilenames`] (below), with a [`CPackFileNode`] at each file.

### Writing

[`CPackFiles::WriteOpen`] makes a new file in the pack and returns it as a [`CPackFile`], a [`CAbstractFile`], to be
written and closed.  Its bytes go on the end of the pack file.

- One file is written at a time: a second WriteOpen before the first file is closed returns [`NULL`].
- A path that is already in the pack can't be written again.
- [`CPackFiles::AddFile`] copies a whole file in.  [`CPackFiles::AddDirectory`] adds every file under a folder that
  isn't hidden, under a folder name of its own in the pack if one is given.
- [`CPackFiles::Kill`] writes the block of names.  A pack file that isn't killed has no names in it.

[`CPackFilePacker`] does the whole job by name: it packs a folder into a pack file on disk (deleting the pack file
first if it is there), unpacks one into a folder, or lists its files and their sizes.

### Reading

A pack opened to read has its header checked and its names read at once.  [`CPackFiles::ReadOpen`] returns a file
of the pack as a [`CPackFile`].

Several files of a pack can be open and read in turn, though there is one pack file underneath with one position.
The [`CPackFiles`] remembers how far reading has got in each open file ([`CPackFileReadArray`]) and seeks whenever
the file being read changes.

[`CPackFiles::StartIteration`] and [`CPackFiles::Iterate`] walk the files, [`CPackFiles::GetNode`] finds one by its
path, and [`CPackFiles::Unpack`] writes them all out under a folder.

## The tree of names

A [`CFilenames`] is a tree of names: each node ([`CFileNode`]) is a directory with its children
([`CFileNodeDirectory`]) or a file that holds one object of the template's type.  What the object is depends on who
has the tree: where a file's bytes are in a pack, or a file's full path on disk.

- A path's parts are separated by `/`, and names are compared exactly: `Wheel.mesh` and `wheel.mesh` are two files.
- [`CFilenames::AddFile`] adds a file and makes the directories on the way to it.  [`CFilenames::GetNode`] finds a
  node by its path.
- [`CFilenames::GetNearestFile`] follows a path as far as a file and gives back the rest of the path after it.
- A directory's children are looked through one by one.
- A node's full name is made by following its parents ([`CBaseFileNode::GetFullName`]).
  [`CFilenames::FixParents`] sets every node's parent again if files were added since it last did; unpacking a pack
  file and walking a [`CFiles`] call it before they ask for names.

## A folder on disk

A [`CFileSystem`] reads the names of every file under a folder into a [`CFilenames`], once, when it is initialised.
Each file's node holds its full path and its extension ([`CFileNodeSystemFile`]).  Hidden files are left out.

[`CFileSystem::GetFilename`] gives the full path of a file named from the folder down.  [`CFileSystem::GetFiles`]
gives every file, or those with an extension, and [`CFileSystem::StartIteration`] walks them.

## A folder and its pack files

A [`CFiles`] is given a folder and the extension its pack files have.  It reads the folder into a [`CFileSystem`]
and opens every file with that extension as a pack file to read.

A pack file's files appear under the pack file's own path without its extension.  With the extension `PAK`, the
file `Wheel.mesh` in the pack file `Models/Cars.PAK` is found as `Models/Cars/Wheel.mesh`, as though the pack file
were a folder.

[`CFiles::GetFile`] finds a file by such a path and returns it unopened:

1. A file on disk with that path, as a [`CDiskFile`].
2. Otherwise a file in a pack file whose path the name starts with, as a [`CPackFile`].  Pack files with longer
   paths are tried first.

So a file on disk hides one of the same path in a pack file.  [`CFiles::StartIteration`] gives every file, those
hidden by another included, the pack files' first and then the folder's.  Each comes with a rank: 8192
([`FILE_SYSTEM_RANK`]) for a file on disk, and for a packed file how deep its pack file is in the folder.
[`CFiles::GetFilenames`] gathers the names into a map, each with its highest rank and how many files have it.

## Tests

The tests are in TestBaseLib: [`Tests/TestBaseLib/TestBaseLib/TestChunkFile.cpp`],
[`Tests/TestBaseLib/TestBaseLib/TestPackFile.cpp`], [`Tests/TestBaseLib/TestBaseLib/TestFiles.cpp`] and their
neighbours.

## Not done

- A pack file can't be added to.  Opening one that exists to write reads its names, then writes the next file from
  just after the header, over the files already there.  This is a bug: a pack with two files that had a third
  added couldn't be read back.  [`CPackFilePacker`] deletes the pack file before it packs, so it doesn't meet it.
- A file of a pack can be opened to read only once in the life of its [`CPackFiles`]: a second
  [`CPackFiles::ReadOpen`] of the same path returns [`NULL`], even after the first was closed.  Where reading got to
  is never forgotten.
- No file is taken out of a pack file, and nothing in one is compressed.
- [`CChunkFileFileSystem`] compares the names of containers without regard to case when it writes and exactly when
  it reads.
- A [`CChunkFileFile`] seeks only when it is reading, and only from the chunk's start.
- No hash is checked on reading.
- [`CChunkFile::ReadChunkEnd`] leaves the file's position wrong: 48 bytes short of the data's end for a chunk
  with no chunks in it, and 4 bytes past the index's end for one with chunks.  Seen in a test.
- [`CChunkFile::SeekStart`] opens the file's own chunk again without closing the one open, so each call leaves the
  stack of open chunks one deeper.
- [`CChunkFile::WriteClose`] with a chunk still open closes the file without its names, and the file can't be read
  back.  [`CChunkFile::ReadOpen`] that fails leaves the file open: [`CChunkFile::ReadClose`] is still needed.
- A [`CFileSystem`] doesn't see files made or deleted after it was initialised.
- Nothing uses a [`CFiles`] but its tests.  StandardLib's [`CObjectsSource`] has one as a member and never calls it.
