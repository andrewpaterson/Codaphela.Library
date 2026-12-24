## [`SPackFileReadPtrPosition`]

How far reading has got in one file of a pack file.  [`CPackFileReadArray`] keeps one for each file of a pack that
was opened with [`CPackFiles::ReadOpen`].

### [`SPackFileReadPtrPosition::psPackFile`]

The file whose position this is: its node in the pack's name tree.

### [`SPackFileReadPtrPosition::iLastReadPos`]

Where the next read of the file starts, counted in bytes from the start of the pack file (not from the start of the
file inside it).

## [`CPackFileReadArray`]

How far reading has got in each file of a pack file that was opened.  A [`CPackFiles`] opened for reading has one
file underneath, with one position, however many of its files are open.  The position belongs to the file read last;
the others' positions wait here.  When a read or seek moves to another file, [`CPackFiles::ChangeReadFiles`] saves
the last file's position here (SetReadPos), looks up the new file's (GetReadPos), and seeks there.

A file gets its entry when [`CPackFiles::ReadOpen`] opens it (BeginReadPos), at the file's first byte, or when
ChangeReadFiles first saves its position, and loses it when it is closed ([`CPackFiles::Close`]).  ReadOpen refuses a
file that has one, as it is open.  Entries are found by searching the array from the start.

A position of 0 means "no entry": GetReadPos returns it for a file it doesn't have.  That can't be confused with a
real position, which is always past the pack's header, except for a file with no bytes, whose start is 0.

### [`CPackFileReadArray::maPtrs`]

The entries, one a file, in the order they were added.

### [`CPackFileReadArray::Init`]

Initialises the array empty.  [`CPackFiles::BeginRead`] calls it when a pack is opened for reading.

### [`CPackFileReadArray::Kill`]

Frees the entries.  [`CPackFiles::EndRead`] calls it.

### [`CPackFileReadArray::GetReadPos`]

Returns where the next read of psPackFile starts, in bytes from the start of the pack file, or 0 if the array has no
entry for it.

### [`CPackFileReadArray::SetReadPos`]

Sets where the next read of psPackFile starts, adding an entry for it if there is none.

- `iLastReadPos`: a position in bytes from the start of the pack file.

### [`CPackFileReadArray::BeginReadPos`]

Adds an entry for psPackFile at its first byte ([`CPackFileNode::FilePos`]).  It doesn't look for an entry the file
already has; [`CPackFiles::ReadOpen`] checks there is none first.

### [`CPackFileReadArray::EndReadPos`]

Takes psPackFile's entry out, or does nothing if it has none.
