## [`CFilenames`]

A tree of file and directory names, each file holding an object of type M.  M is the class template's parameter.  A
path is split at each '/' into names, and each name is a node under the one before it, starting from a root directory
with no name.  A node ([`CFileNode`]) is either a directory, which holds its children, or a file, which holds an
M.  Names are compared exactly, case included ([`CBaseFileNode::Is`]), and a directory's children are searched one by
one.

Two classes keep one.  [`CFileSystem`] keeps the names of the files in a folder on disk, with M a
[`CFileNodeSystemFile`].  [`CPackFiles`] keeps the names of the files inside a pack file, with M a [`CPackFileNode`].

Each node keeps a pointer to its parent, set when the node is added.  The root's children point at the root, which is
held inside the CFilenames itself; so if the object holding the CFilenames moves in memory, those pointers are left
pointing at where it was.  [`CFiles`] keeps its pack files in an array that moves as it grows, and calls
[`CPackFiles::FixParents`] before walking one's names ([`CFiles::IterateInPackFiles`]); [`CPackFiles::Unpack`] calls
it too.  The nodes further down don't move: each directory holds its children in a [`CFreeList`], whose elements stay
where they are put.

### [`CFilenames::mcRoot`]

The root directory, a node with an empty name and no parent.  Every path starts from it.

### [`CFilenames::mbParentsValid`]

Whether FixParents has set every node's parent since the last AddFile.  Init and AddFile clear it, and FixParents sets
it.  Moving the CFilenames doesn't clear it, so FixParents after a move does nothing if it had already run since the
last AddFile.

### [`CFilenames::Init`]

Initialises the tree empty: the root becomes a directory with no name and no parent, and the parents are marked as
needing FixParents.

### [`CFilenames::Kill`]

Frees the tree: the root, and through it every directory and file under it.

### [`CFilenames::GetRoot`]

Returns the root directory.  [`CFileSystem::StartIteration`] and [`CPackFiles::StartIteration`] walk the tree from it,
and CPackFiles writes and unpacks its names from it.

### [`CFilenames::GetNode`]

Finds the node a path names, following the path's names down from the root.

- Returns: the file or directory node at the end of the path; NULL if a name on the way isn't there, or if the path
  goes on past a file.

### [`CFilenames::AddFile`]

Adds a file at the end of a path, and the directories before it that aren't there yet.  It marks the parents as
needing FixParents, even if it adds nothing.

- Returns: the new file's node.  If the path names a node that is already there, it returns that node, which may be
  a directory.  It returns NULL if one of the names before the last is a file.

### [`CFilenames::GetNearestFile`]

Finds the file at the end of a path, or the file the path goes on past.  In the second case it appends the rest of the
path, after the file's name, to pszRemaining.  [`CFiles::GetSystemFile`] calls it through
[`CFileSystem::GetFileNode`], and takes the file only when nothing remains.

- Returns: the file's M; NULL if a name on the way isn't there, or if the path ends at a directory.

### [`CFilenames::FixParents`]

Sets every node's parent again from the tree, so that the root's children point at the root where it is now.  It does
nothing if it has already run since the last AddFile (mbParentsValid).  CPackFiles calls it before walking or
unpacking its files ([`CPackFiles::FixParents`]).
