## [`CFileNodeDirectory`]

A directory's children in a CFilenames tree, kept in a free list.  Each [`CFileNode`] that is a directory holds
one, and a [`CFilenames`] adds, finds and walks the tree's nodes through it.  The children are whole nodes, held in a
[`CFreeList`], so a child stays where it was put while others are added: the iterators of [`CFileSystem`] and
[`CPackFiles`] keep pointers to directories as they walk.

A directory doesn't keep its children in order of name: they are in the order they were added, and Get looks at each
in turn.  Nor do AddFile and AddDirectory check whether the name is there already; [`CFilenames::AddFile`] calls Get
first.

[`CFileSystem`] and [`CPackFiles`] are friends: they walk a directory's children in maNodeFiles directly.

### [`CFileNodeDirectory::maNodeFiles`]

The children, each a whole [`CFileNode`] with the same M.  Init initialises it and Kill frees it, after
killing each child.  AddFile and AddDirectory add to it; Get and FixParents read it, and so do
[`CFileSystem::Iterate`] and [`CPackFiles`], which walk it.

### [`CFileNodeDirectory::Init`]

Initialises the directory with no children.

### [`CFileNodeDirectory::Kill`]

Kills each child, so a child directory frees everything under it, then frees the free list.

### [`CFileNodeDirectory::Get`]

Finds the child named szName, looking at each child in the order they were added and comparing names exactly, case
included ([`CBaseFileNode::Is`]).

- Returns: the child, a file or a directory; NULL if none has the name.

### [`CFileNodeDirectory::AddFile`]

Adds a file named szName to the directory, initialising its M, and returns it.  It doesn't check whether a child of
that name is there already.

- `szName`: the file's own name, one part of a path.
- `pcParent`: the node holding this directory, which becomes the file's parent.
- Returns: the new file's node; NULL, with nothing added, if there is no memory for it or its name.

### [`CFileNodeDirectory::AddDirectory`]

Adds an empty directory named szName to the directory, and returns it.  It doesn't check whether a child of that name
is there already.

- `szName`: the directory's own name, one part of a path.
- `pcParent`: the node holding this directory, which becomes the new directory's parent.
- Returns: the new directory's node; NULL, with nothing added, if there is no memory for it or its name.

### [`CFileNodeDirectory::FixParents`]

Sets every child's parent to pcContaintingNode, the node holding this directory, and does the same in each child
directory, all the way down.  A [`CFilenames`] calls it on its root ([`CFilenames::FixParents`]) after it may have
moved in memory: the nodes below the root never move, but the root's children point at the root.
