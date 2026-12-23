## [`CPackFiles`]

A pack file: many files, each named by a path, kept in one file.  The file underneath is any [`CAbstractFile`]: a
[`CDiskFile`] for a .PAK file on disk, or a [`CMemoryFile`].  Init opens it for reading (PFM_Read) or for writing
(PFM_Write), and the pack stays in that mode until Close or Kill.  The pack takes the file over: Kill kills it, and
frees it if it must be freed (mbBasicFileMustFree, which DiskFile and MemoryFile set).

Its users:

- [`CPackFilePacker`] packs a folder into a .PAK file, unpacks one, and lists one's files.
- [`CFiles`] opens every .PAK file under a folder for reading (each in a [`CPackFileOffset`]), finds files in them by
  path beside the folder's own files ([`CFiles::GetPackFile`]), and walks them ([`CFiles::IterateInPackFiles`]).
- [`CAsm65Library::Write`] writes an assembled library as a pack, a file named "Library" and one for each object, and
  [`CAsm65Library::Read`] reads it back.

A pack file holds, in order:

1. A [`CFileHeader`] naming its writer, [`PACK_FILE_WRITER`] ("PACKED FILE"), and version, [`PACK_FILE_VERSION`].
2. Eight bytes: where the names start.  They are 0 until the pack's names are written, when it is closed.
3. The files' bytes, one file after another, in the order they were written.
4. The names: a four-byte count of files, then each file's path ([`CChars::WriteString`], without a leading '/'),
   its start and its size, eight bytes each ([`CPackFileNode::Save`]).  The files are written in the order of the
   name tree: each directory's children in the order they were added, a subdirectory's files where it comes.

ReadNodes reads the names as a chain of blocks, each followed by the eight-byte position of the next, until a read
fails at the end of the file.  WriteNodes writes one block each time the pack is written, and files added later start
after the position that follows it.

A pack is written one file at a time.  WriteOpen adds a path to the name tree and returns a [`CPackFile`] open for
writing; its bytes go at the end of what is written so far.  Closing it lets the next file be opened.  AddFile and
AddDirectory copy files in from elsewhere.  A path already in the pack can't be written again, and nothing can be
taken out or rewritten.  The names are written by Close, or by Kill if Close wasn't called, so a
pack that is neither closed nor killed can't be read.

Opening a file that already holds a pack for writing adds files to it.  BeginWrite reads its names and leaves the
file's position after them, so nothing already in the pack is written over but the position of the next block, and
Close writes the names not written before ([`CPackFileNode::IsNameWritten`]) as another block.  A pack whose adding
was cut short, by a crash say, still reads as it was before.

Init reads the header and the names into a tree of paths ([`CFilenames`], mcNames), each file holding a
[`CPackFileNode`] that says where its bytes are.  ReadOpen returns a [`CPackFile`] open for reading.

Several files can be open at once, but the file underneath has one position.  The pack keeps which file it belongs
to (mpsLastAccessed) and keeps the other files' positions in a [`CPackFileReadArray`] (maReads).  When a read or seek
is for another file, ChangeReadFiles saves the position, seeks to the other file's, and makes it the file the
position belongs to.  Three faults in this:

- A file that ReadOpen opened can't be opened again with ReadOpen until the pack is killed: its position stays in
  maReads after it is closed, and ReadOpen refuses a file that has one.
- Closing any file forgets which file the position belongs to (Close), without saving it.  So closing one file while
  another was read last loses where that other one had got to: its next read goes back to its position when it was
  last switched away from (or its first byte).  TestPackFileReadWriteMultipleFiles closes the file read last, which
  works.
- A file that wasn't opened with ReadOpen has no saved position (one from [`CFiles::GetPackFile`] or from Unpack).
  ChangeReadFiles sets the pack's position to 0 for it rather than to the file's start, though it seeks the file
  underneath to the right byte.  Reads then start in the right place, but Read's stop at the file's end is too far by
  the file's start, Tell is wrong, and a seek from EFSO_CURRENT goes to the wrong place.  [`CFileCopier`], which
  Unpack uses, reads exactly the file's size, so unpacking works.

### [`CPackFiles::mcFile`]

The file underneath, which every read and write goes through.  Init sets it, and Kill kills it.

### [`CPackFiles::mcNames`]

The tree of the pack's paths, each file node holding its [`CPackFileNode`].  WriteOpen and ReadNode add to it, and
WriteNodes writes it.

### [`CPackFiles::meMode`]

Whether the pack is open for reading (PFM_Read) or writing (PFM_Write), closed (PFM_Closed), or holds nothing
(PFM_None).  Init sets it, Close changes it, and Kill and an Init that fails end it.

### [`CPackFiles::miNodes`]

Where the names start, read from the header.  WriteHeader writes it as 0 in a new pack; ReadNodes follows it to the
first block of names and sets it to each next block's position as it goes.

### [`CPackFiles::miNextNodesPtr`]

Where in the file to write the position of the next names block: the eight bytes after the header for a new pack,
or the end of the last names block read.  WriteHeader, ReadHeader and ReadNodes set it, and WriteNodes writes there.

### [`CPackFiles::mpsLastAccessed`]

When writing, the file open for writing, or NULL if none is.  When reading, the file the underlying file's position
belongs to, or NULL.  WriteOpen and ChangeReadFiles set it, and Close clears it.

### [`CPackFiles::miPosition`]

Where the next byte is read or written, in bytes from the start of the pack file.  When writing it is the end of what
is written; when reading it is mpsLastAccessed's position.  Write, PrivateRead and PrivateSeek move it,
ChangeReadFiles sets it, and the header and names reads set it as they go.

### [`CPackFiles::maReads`]

The positions of the files opened for reading other than the one the underlying file's position belongs to.
ReadOpen adds a file to it; ChangeReadFiles saves and looks up positions in it.  Used only when reading.

### [`CPackFiles::Init`]

Initialises the pack over pcFile with no names, then opens it: for reading, it reads the header and the names
(BeginRead); for writing, it writes a header to an empty file, or reads the header and names of one that has bytes
already (BeginWrite).

When it fails it closes the file, writing nothing more to it, and frees all the pack holds, killing pcFile as Kill
does.  Kill may be called after that and does nothing.

- `eMode`: PFM_Read or PFM_Write.
- Returns: false if the file can't be opened, or its header or names can't be read; reading a pack that was never
  closed fails here, since its names' position is 0.

### [`CPackFiles::Kill`]

Finishes the pack, if Close hasn't, and frees it: it kills the file underneath, freeing it if it must be freed, and
frees the read positions and the name tree.  It can't say that the names weren't written; code that writes a pack
calls Close first.

A [`CPackFile`] still open isn't closed or freed: its owner does that.

### [`CPackFiles::Close()`]

Finishes the pack and closes its file.  For a pack being written it writes the names not written yet
first (EndWrite), and closes the file even if they can't be written.  No file of the pack can be opened after it.
The pack still has to be killed.

- Returns: false if the names can't be written, the file can't be closed, or the pack isn't open.

### [`CPackFiles::Release`]

Frees the read positions and the name tree, and kills the file underneath, which is closed already.  Kill and an Init
that fails call it.

### [`CPackFiles::IsWriteMode`]

Whether the pack was opened for writing.

### [`CPackFiles::IsReadMode`]

Whether the pack was opened for reading.

### [`CPackFiles::WriteOpen`]

Adds szFilename to the pack and returns a new [`CPackFile`] for it, open for writing, which is now the file being
written.  The file's start is set by its first byte ([`CPackFiles::Write`]).

The CPackFile is malloced and frees itself when the [`CFileBasic`] it is given to is killed; given to none, its
caller kills and frees it.

- `szFilename`: the file's path in the pack, its names split at each '/', without a leading '/'.
- Returns: NULL if the pack isn't open for writing, another file is open for writing, the path is in the pack
  already (as a file or a directory), or a name on the way is a file.

### [`CPackFiles::ReadOpen`]

Returns a new [`CPackFile`] for szFilename, open for reading at its first byte.  It records the file's position in
maReads, and if another file's position is current it switches the underlying file to this one (ChangeReadFiles).
The CPackFile is freed as WriteOpen's is.

- Returns: NULL if the pack isn't open for reading, the path isn't a file in it, or the file was opened with ReadOpen
  before, even if it has been closed since (unless it has no bytes).

### [`CPackFiles::AddFile`]

The public AddFile copies pcFile into the pack as szFilename: it opens it with WriteOpen and copies with
[`CFileCopier::Copy`], which opens pcFile, reads it whole, closes it and kills it (freeing it if it must be freed).
pcFile must not be open.  If the copy fails part way, the path stays in the pack with the bytes written.

- `pcFile`: the file to copy in; the pack takes it over.
- `szFilename`: its path in the pack, as WriteOpen takes it.
- Returns: false if WriteOpen refuses the path, or the copy fails.

The protected AddFile adds szFullName to the name tree, with the directories before it that aren't there yet
([`CFilenames::AddFile`]).  It returns the new file's node; the node already there if the path is in the tree (which
may be a directory); or NULL if a name before the last is a file.

### [`CPackFiles::AddDirectory`]

Copies every file under szDirectory, its subdirectories' too, into the pack with AddFile.  Hidden files are left
out.  Each file's path in the pack is its path under szDirectory, with '/' between its names, after szPackDirectory
and a '/' if szPackDirectory is given.  The files go in the order [`CFileUtil::FindAllFiles`] lists them, each
subdirectory's before the directory's own.

- `szPackDirectory`: the directory in the pack to put the files under, or NULL for the pack's root.
- Returns: false if [`CFileUtil::FindAllFiles`] fails (a folder that isn't there), or a file can't be added; it stops
  at that file, and the files added before it stay.  An empty folder adds nothing and succeeds.

### [`CPackFiles::StartIteration`]

Initialises psIter, starts it at the root of the name tree, and returns the first file (Iterate).  psIter needn't be
initialised first; one that was in use must be stopped first, or its stack is lost.

- Returns: the first file's node, or NULL if the pack has no files.

### [`CPackFiles::Iterate`]

Moves psIter to the next file and returns it.  It moves the directory at the top of psIter's stack on to its next
child.  If that child is a directory, it pushes it and goes on into it; if it is a file, it makes it psIter's current
file and returns it.  Past a directory's last child, it pops the directory and goes on in the one above.

- Returns: the next file's node, or NULL when every file has been returned.

### [`CPackFiles::StopIteration`]

Frees psIter.

### [`CPackFiles::GetFiles`]

Adds the node of every file in the pack to pcPackFiles, in the order Iterate walks them.  pcPackFiles must be
initialised.  A node's path ([`CBaseFileNode::GetFullName`]) follows its parents, which FixParents must have set if
the pack has moved in memory ([`CFilenames`] says why).

### [`CPackFiles::GetNode`]

Finds the node szFullName names in the name tree, comparing names exactly, case included.

- Returns: the file or directory node; NULL if the path isn't in the pack.

### [`CPackFiles::Unpack`]

Writes every file in the pack under szDirectory as a file on disk, at its path in the pack with the system's
separators, making the directories it needs.  It fixes the tree's parents first (FixParents), since the paths follow
them, then unpacks the tree (RecurseUnpack).  Files already on disk are replaced.

- Returns: false if any file can't be unpacked; it goes on with the rest.  A pack open for writing can't be read, so
  unpacking one fails.

### [`CPackFiles::FixParents`]

Sets each node's parent again from the tree ([`CFilenames::FixParents`]), so that the root's children point at the
root where the pack is now.  [`CFiles::IterateInPackFiles`] calls it, since [`CFiles`] keeps its packs in an array
that moves as it grows.

### [`CPackFiles::GetFilename`]

Returns the name of the file underneath ([`CFileBasic::GetFilename`]).

### [`CPackFiles::BeginRead`]

Initialises maReads, opens the file underneath for reading, and reads the header and the names.

- Returns: false if the file can't be opened, or the header or names can't be read.

### [`CPackFiles::BeginWrite`]

Opens the file underneath for reading and writing, making it if it isn't there.  An empty file gets a new header
(WriteHeader); one with bytes has its header and names read, and is made ready for more files (BeginAdding).

- Returns: false if the file can't be opened, the header can't be written or read, the names can't be read or the pack
  can't be added to.

### [`CPackFiles::BeginAdding`]

Makes a pack whose names have been read ready for more files.  It writes eight zero bytes after the last block of
names, where WriteNodes will write the position of the next block, and leaves the file after them, where the next file
goes.

- Returns: false if the bytes can't be written.

### [`CPackFiles::EndRead`]

Frees maReads and closes the file underneath.

- Returns: false if the file can't be closed.

### [`CPackFiles::EndWrite`]

Writes the names not written yet (WriteNodes) and closes the file underneath, whether or not they could be written.

- Returns: false if the names can't be written or the file can't be closed.

### [`CPackFiles::Close(CPackFile*)`]

Flushes the file underneath if the pack is being written, and forgets which file was last read or written
(mpsLastAccessed), so another file can be opened for writing.  It doesn't look at pcPackFile: closing any file
forgets the last one, whichever it was.  [`CPackFile::Close`] calls it.

- Returns: true.

### [`CPackFiles::Read`]

Reads up to iCount elements of iSize bytes of psPackFile into pvBuffer, switching the underlying file to psPackFile
first if another file was read last (ChangeReadFiles).

- Returns: how many whole elements were read (PrivateRead); 0 if the pack isn't open for reading.

### [`CPackFiles::Seek`]

Moves psPackFile's position (PrivateSeek), switching the underlying file to psPackFile first if another file was read
last (ChangeReadFiles).

- Returns: false if the pack isn't open for reading, or PrivateSeek fails.

### [`CPackFiles::Write`]

Writes iCount elements of iSize bytes from pvBuffer for psPackFile, which must be the file WriteOpen opened last.
The bytes go at the end of what is written; the first write sets the file's start there
([`CPackFileNode::SetFilePos`]), and each adds the bytes written to its size.

- Returns: how many elements were written; 0 if the pack isn't open for writing or psPackFile isn't the file being
  written.

### [`CPackFiles::Tell`]

Returns psPackFile's position, in bytes from its start.  When reading, it switches the underlying file to psPackFile
first if another file was read last (ChangeReadFiles).  It is wrong in two cases: for a file being written that has
no byte yet, it returns the position in the pack file, since the file's start is still 0; and for a file that wasn't
opened with ReadOpen (the class's description says why).  Its second check of mpsLastAccessed can never be true.

- Returns: -1 if the pack is being written and psPackFile isn't the file being written.

### [`CPackFiles::Flush`]

Flushes the file underneath.

- Returns: false if the pack isn't open for writing.

### [`CPackFiles::PrivateRead`]

Reads up to iCount elements of iSize bytes from the underlying file's position, stopping at psPackFile's end.  If
fewer bytes than asked for are left in the file, it reads only the whole elements that fit.  It moves miPosition on
by the bytes asked for, not by those the underlying read returned.

- Returns: how many elements were read; 0 at or past the file's end.

### [`CPackFiles::PrivateSeek`]

Seeks the underlying file to iOffset bytes from psPackFile's start (EFSO_SET), from miPosition (EFSO_CURRENT), or back
from psPackFile's end (EFSO_END: a positive iOffset counts back, the opposite of C's fseek).  A position before the
file's start becomes its start.

- Returns: false for another origin, or a position at or past the file's end (so seeking to the end itself fails).

### [`CPackFiles::ChangeReadFiles`]

Makes psPackFile the file the underlying file's position belongs to.  It saves the last file's position in maReads,
looks up psPackFile's, and seeks the underlying file there, or to psPackFile's start if maReads has none for it.

If maReads has none, it sets miPosition to 0 rather than to the file's start: the fault for a file not opened with
ReadOpen that the class's description gives.

- Returns: true.

### [`CPackFiles::ClassName`]

Returns "CPackFiles".  Nothing calls it.

### [`CPackFiles::WriteHeader`]

Writes the pack's header and eight bytes of 0 for the names' position, and sets miPosition after them, where the
first file's bytes will go, and miNextNodesPtr to the eight bytes.

- Returns: false if either write fails.

### [`CPackFiles::ReadHeader`]

Reads the pack's header, checking its writer and version, and the names' position into miNodes; then sets
miPosition after them and miNextNodesPtr to the names' position's eight bytes.

- Returns: false if the header isn't a pack's of this version, or a read fails.

### [`CPackFiles::ReadNodes`]

Reads every block of names, following miNodes from block to block, into the name tree (ReadNode for each file).  After
each block it sets miNextNodesPtr to the block's end, and reads the next block's position there; it stops when that
read fails, at the end of the file, or the position is 0, as it is in a pack opened to be added to that nothing was
added to.  Then it seeks back to where it started, just after the header.

- Returns: false if miNodes is 0 (the names were never written), or a file's name or node can't be read.

### [`CPackFiles::ReadNode`]

Reads one file's path, adds it to the name tree, and reads its node ([`CPackFileNode::Load`]) into it.

- Returns: false if the path can't be read, it names a directory or goes through a file, or the node can't be read.

### [`CPackFiles::WriteNodes`]

Writes the names not written yet as a block at the end of the file, or nothing if there are none and the pack has
files already: it writes the end's position at miNextNodesPtr, then at the end a four-byte count of the names and the
names (WriteUnwrittenNames).

- Returns: false if miNextNodesPtr is 0 (no header was written or read), or a write fails.

### [`CPackFiles::GetNumUnwrittenNames`]

How many files in the name tree have no name written yet (RecurseGetNumUnwrittenNames from the root).

### [`CPackFiles::RecurseGetNumUnwrittenNames`]

How many files at or under pcNode have no name written yet.

### [`CPackFiles::WriteUnwrittenNames`]

Writes the path and node of each file whose name isn't written yet, walking the tree from the root
(RecurseWriteUnwrittenNames).

- Returns: false if a write fails.

### [`CPackFiles::RecurseWriteUnwrittenNames`]

Writes the path and node of each file at or under pcNode whose name isn't written yet, in the tree's order.  pszPath
holds pcNode's path, each name after a '/'; a file's path is written without the first '/'.  Writing a node marks
its name written ([`CPackFileNode::Save`]).

- Returns: false if a write fails, stopping there.

### [`CPackFiles::RecurseUnpack`]

Writes each file at or under pcNode to szDestination, at its path in the pack: it makes the file's directory and
copies the file's bytes there with [`CFileCopier::Copy`], replacing a file already there.  A directory goes on to its
other children when one fails.

- Returns: false if any file failed, or pcNode is neither a file nor a directory.
