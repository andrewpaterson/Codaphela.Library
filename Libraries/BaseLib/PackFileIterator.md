## [`SPackFileIteratorPosition`]

One directory on a CPackFileIterator's stack, and the child it is at.  [`CPackFiles::Iterate`] reads and moves it.

### [`SPackFileIteratorPosition::pcNode`]

The directory being walked, a node of the pack's name tree.

### [`SPackFileIteratorPosition::iIndex`]

The index of the directory's child the walk is at.  [`CPackFileIterator::Push`] sets it to -1, which as an unsigned
size is its largest value, so that [`CPackFiles::Iterate`]'s first increment makes it 0, the first child.

## [`CPackFileIterator`]

Where a walk over a pack file's files has got to.  [`CPackFiles::StartIteration`] initialises it and starts the walk
at the root of the pack's name tree, [`CPackFiles::Iterate`] moves it to the next file, and
[`CPackFiles::StopIteration`] frees it.  The walk is depth first: it goes through each directory's children in the
order they were added to it, and goes into a subdirectory where it meets one, walking it whole before going on.  Only
files are returned, never directories.

The iterator holds a stack, one entry for each directory from the root down to the one being walked, each with the
index of the child it is at.  It moves nothing itself: [`CPackFiles::Iterate`] pushes, peeks and pops.

[`CPackFiles::GetFiles`] walks a pack with one to list its files.  [`CFiles`] walks the files in each of its pack
files with the one in its [`CFileIterator`].

### [`CPackFileIterator::macDepth`]

The stack of directories, the root first and the directory being walked last.

### [`CPackFileIterator::mpcCurrent`]

The file the walk returned last, or NULL before the first.  [`CPackFiles::Iterate`] sets it.

### [`CPackFileIterator::Init`]

Initialises the iterator with an empty stack and no current file.

### [`CPackFileIterator::Kill`]

Frees the stack and forgets the current file.

### [`CPackFileIterator::Push`]

Adds pcNode, a directory, to the top of the stack, before its first child.

### [`CPackFileIterator::Peek`]

Returns the top of the stack, the directory being walked and the child it is at, or NULL if the stack is empty.

### [`CPackFileIterator::Pop`]

Takes the top directory off the stack, so that the walk goes on in the directory above it.

### [`CPackFileIterator::SetCurrent`]

Sets the file the walk returned last.

### [`CPackFileIterator::Current`]

Returns the file the walk returned last, or NULL before the first.
