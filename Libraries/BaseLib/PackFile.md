## [`CPackFile`]

One file inside a pack file, read or written through its CPackFiles.  It is a [`CAbstractFile`], so a
[`CFileBasic`] or a [`CFileCopier`] can read and write it as any other file, but it holds no bytes or position of its
own: each call checks the mode the file was opened in and passes the call to its [`CPackFiles`], with the file's
node ([`CPackFileNode`]), which says where its bytes are.

There are three ways to get one, each made by the [`PackFile`] helper in this header (malloced, with
mbBasicFileMustFree set, so the [`CFileBasic`] it is given to frees it when killed):

- [`CPackFiles::WriteOpen`] adds a new file to a pack opened for writing and returns it open for writing.
- [`CPackFiles::ReadOpen`] returns a file of a pack opened for reading, open for reading.
- [`CFiles::GetPackFile`] returns one that isn't open, and [`CPackFiles::Unpack`] makes one for each file; Open opens
  it.  Reading one of these has a fault [`CPackFiles::ChangeReadFiles`] describes.

A pack file is written once, from start to end, one file at a time, and read afterwards.  So a CPackFile can't be
truncated, deleted, or written in a pack opened for reading; it can seek only while reading.

### [`CPackFile::mpcPackFiles`]

The pack file this file is in, which every read, write and seek goes through.  Init sets it.

### [`CPackFile::mpsPackFileNode`]

The file's node in the pack's name tree: where its bytes are and how many there are.  Init sets it.  The node
belongs to the pack ([`CPackFiles::Kill`] frees it), not to this file.

### [`CPackFile::miPos`]

Unused: Init sets it to 0 and nothing reads it.  The file's position is kept by its [`CPackFiles`].

### [`CPackFile::meMode`]

How the file is open: EFM_Write_Create for writing, EFM_Read for reading, or EFM_Unknown when it is closed.  Open
sets it and Close clears it.  Read, Write, Seek, Tell and Flush do nothing in the wrong mode.

### [`CPackFile::Init`]

Initialises the file as a closed file of pcPackFiles whose bytes psPackFileNode places.

### [`CPackFile::Kill`]

Does nothing.  Its comment says the node must be freed, but the node is part of the pack's name tree, which
[`CPackFiles::Kill`] frees; the comment is wrong.

### [`CPackFile::Open`]

Opens the file for writing if eFileMode is EFM_Write_Create or EFM_Write_Replace and the pack was opened for writing,
or for reading if eFileMode is EFM_Read and the pack was opened for reading.  Either write mode opens it as
EFM_Write_Create: a file in a pack is written once, so it is always empty when it is opened for writing.  It doesn't
check the file isn't open already.

- Returns: false for any other mode, or a mode the pack wasn't opened in.

### [`CPackFile::Close`]

Closes the file and calls [`CPackFiles::Close(CPackFile*)`], which flushes a pack being written and lets another file
be written.

- Returns: false if the file wasn't open.

### [`CPackFile::Read`]

Reads up to iCount elements of iSize bytes into pvBuffer through [`CPackFiles::Read`], which stops at the file's end.

- Returns: how many whole elements were read; 0 if the file isn't open for reading.

### [`CPackFile::Seek`]

Moves where the next read starts, through [`CPackFiles::Seek`]: iOffset bytes from the file's start (EFSO_SET), from
where it is (EFSO_CURRENT), or back from its end (EFSO_END, which counts back for a positive iOffset, the opposite of
C's fseek).  A position before the file's start becomes its start.

- Returns: false if the file isn't open, if the pack is being written (seeking works only while reading), or if the
  position is at or past the file's end.

### [`CPackFile::Write`]

Writes iCount elements of iSize bytes from pvBuffer at the end of the pack file, through [`CPackFiles::Write`], which
adds them to the file's size.

- Returns: how many elements were written; 0 if the file isn't open for writing.

### [`CPackFile::Tell`]

Returns where the next read or write is, through [`CPackFiles::Tell`], counted from the file's start.  It returns 0
if the file isn't open, and -1 if the pack can't say.  The value is wrong in two cases [`CPackFiles::Tell`] gives.

### [`CPackFile::IsOpen`]

Whether the file is open, for reading or writing.

### [`CPackFile::Size`]

Returns how many bytes the file has: all of them for a file being read, those written so far for one being written.

### [`CPackFile::Truncate`]

Logs an error and returns false: a file in a pack can't be made shorter.

### [`CPackFile::Flush`]

Flushes the pack file's underlying file through [`CPackFiles::Flush`].

- Returns: false if the file isn't open for writing.

### [`CPackFile::Delete`]

Returns false: a file can't be taken out of a pack.  The call that would have done it is commented out.

### [`CPackFile::GetFilename`]

Returns NULL: a file in a pack has no name of its own on disk.  Its path is its node's place in the pack's name tree
([`CBaseFileNode::GetFullName`]).
