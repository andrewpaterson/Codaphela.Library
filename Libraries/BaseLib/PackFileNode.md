## [`CPackFileNode`]

Where one file's bytes are in a pack file, and whether its name is written.  It is what each file node of a
[`CPackFiles`]' name tree holds (the M of its [`CFilenames`], reached through [`CFileNode::File`]): the file's start,
in bytes from the start of the pack file, and its size in bytes.  The file's path is the node's place in that tree, not
part of this class.

A file's bytes are one run in the pack file, written once.  [`CPackFiles::Write`] sets the start at the first byte
written and adds to the size as it writes.  A file with no bytes written keeps a start of 0, which no file's bytes can
have, since the pack's header comes first.  [`CPackFiles::Read`] and [`CPackFiles::Seek`] keep within the run.

[`CPackFiles::Close()`], or Kill if Close wasn't called, writes the names of a pack opened for writing: each file's
path, then its node (Save).  Only the names not written yet are written, so that the names a pack already held, read
back with Load, aren't written again.

### [`CPackFileNode::muiFilePos`]

Where the file's first byte is in the pack file, or 0 if no byte has been written.  SetFilePos and Load set it.

### [`CPackFileNode::muiSize`]

How many bytes the file has.  IncreaseSize adds to it as the file is written, and Load sets it.

### [`CPackFileNode::mbNameWritten`]

Whether the file's name and node are in the pack file already.  Init clears it, and Load and Save set it.
[`CPackFiles::RecurseWriteUnwrittenNames`] writes a file's name only while it is clear.

### [`CPackFileNode::Init`]

Initialises the node as a file with no bytes, at position 0, whose name isn't written.  [`CFileNode::InitFile`]
calls it when a file is added to the tree.

### [`CPackFileNode::Kill`]

Does nothing: the node holds nothing to free.  [`CFileNode::Kill`] calls it as the tree is freed.

### [`CPackFileNode::Load`]

Reads the file's start and size, each 8 bytes, and marks its name as written, since a node read from a pack file was
written there with its name.

- Returns: false if either read fails.

### [`CPackFileNode::Save`]

Writes the file's start and size, each 8 bytes, and marks its name as written.  [`CPackFiles`] writes the file's path
just before it.

- Returns: false if either write fails.

### [`CPackFileNode::FilePos`]

Returns where the file's first byte is in the pack file, or 0 if no byte has been written.

### [`CPackFileNode::Size`]

Returns how many bytes the file has.

### [`CPackFileNode::IsNameWritten`]

Whether the file's name and node are in the pack file already.

### [`CPackFileNode::IsInitialised`]

Whether the file has a start in the pack file: its start isn't 0.  A file being written gets one at its first write.

### [`CPackFileNode::SetFilePos`]

Sets where the file's first byte is in the pack file.  [`CPackFiles::Write`] calls it at the file's first write.

### [`CPackFileNode::IncreaseSize`]

Adds iSize bytes to the file's size.  [`CPackFiles::Write`] calls it with the bytes each write wrote.
