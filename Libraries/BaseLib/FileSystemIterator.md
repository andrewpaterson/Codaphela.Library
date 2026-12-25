## [`SFileSystemIteratorPosition`]

A directory a CFileSystemIterator is in, and the child it is at.  [`CFileSystemIterator::Push`] makes one for each
directory the walk goes down into, and [`CFileSystem::Iterate`] moves it on.

### [`SFileSystemIteratorPosition::pcNode`]

The directory's node.  Push sets it; [`CFileSystem::Iterate`] reads the directory's children through it.

### [`SFileSystemIteratorPosition::sChild`]

Where in the directory's children ([`CFileNodeDirectory::maNodeFiles`]) the walk is.  Push sets it before the first
child, as [`CFreeList::Iterate`] takes a NULL psCurrent, and [`CFileSystem::Iterate`] moves it to each child.

## [`CFileSystemIterator`]

Where a walk over a CFileSystem's files has got to, one level a directory.  It holds a stack of positions
([`SFileSystemIteratorPosition`]), the root at the bottom and the directory the walk is in at the top, and the last
file returned.  It only keeps the state: [`CFileSystem::StartIteration`], [`CFileSystem::Iterate`] and
[`CFileSystem::StopIteration`] move it, and a caller passes it to them and does nothing else with it.  [`CFiles`]
walks a folder's files with the one its [`CFileIterator`] holds.

The positions hold pointers to the tree's directories, the root among them, which is inside the [`CFileSystem`]: the
CFileSystem mustn't move or be killed during a walk.  The other directories stay where they are ([`CFreeList`] keeps
each where it was put).

### [`CFileSystemIterator::macDepth`]

The stack of directories the walk is in, the root first.  Init initialises it and Kill frees it; Push adds to its
top, Pop takes the top off, and Peek returns the top.

### [`CFileSystemIterator::mpcCurrent`]

The last file [`CFileSystem::Iterate`] returned, or NULL before the first.  Init and Kill set it to NULL, SetCurrent
sets it and Current returns it.

### [`CFileSystemIterator::Init`]

Initialises the iterator with an empty stack and no current file.  [`CFileSystem::StartIteration`] calls it.

### [`CFileSystemIterator::Kill`]

Frees the stack and clears the current file.  [`CFileSystem::StopIteration`] calls it.

### [`CFileSystemIterator::Push`]

Adds the directory pcNode to the top of the stack, before its first child.

### [`CFileSystemIterator::Peek`]

Returns the position at the top of the stack, the directory the walk is in; NULL when the stack is empty, which is
when the walk has finished.

### [`CFileSystemIterator::Pop`]

Takes the position at the top of the stack off, when the walk has finished that directory.

### [`CFileSystemIterator::SetCurrent`]

Sets the current file to pcNode.

### [`CFileSystemIterator::Current`]

Returns the current file, the last one [`CFileSystem::Iterate`] returned.
